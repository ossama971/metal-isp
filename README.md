# metal-isp

A camera image signal processor (ISP) written from scratch in C++. It takes **real Bayer RAW files**
from a Nikon D800 to a finished sRGB image, first as a CPU reference and then on the **GPU with
Metal**. Each stage is checked against reference numbers and, eventually, scored with objective
image-quality metrics.

> **Status:** early work in progress, Milestone 0 (project setup and first GPU kernel). Done so
> far: build system, test framework, the core image types (`Mosaic`, `RgbImage`), and a RAW loader
> (`load_raw`) that reads the D800's visible 7378 × 4924 Bayer mosaic and its metadata (black and
> white level, as-shot white balance, camera matrix, CFA pattern) through LibRaw, a PNG writer,
> `raw_peek`, a viewer for the raw mosaic, and a Metal context (`MetalContext`) that opens the GPU
> and compiles kernels from `shaders/` at run time. Next: running the first kernel and timing it.

## Pipeline

| Stage | Method | CPU | GPU (Metal) |
|---|---|---|---|
| Unpack RAW | LibRaw (decoding only) | done | — |
| Black / white level | metadata, verified on a dark frame | planned | planned |
| White balance | as-shot, gray patch, gray world | planned | planned |
| Demosaic | bilinear, Malvar–He–Cutler (2004) | planned | planned |
| Color correction | camera RGB → XYZ → linear sRGB | planned | planned |
| Tone and output | exposure, global tone curve, sRGB encoding | planned | planned |

Later milestones add an image-quality toolkit (ΔE2000 on a ColorChecker against the camera JPEG,
SSIM, noise), GPU optimization, **local tone mapping**, and **burst align and merge**. The full
roadmap is in the [design document](docs/superpowers/specs/2026-11-08-metal-isp-design.md).

## Requirements

- macOS on Apple silicon, Xcode (for the Metal framework), CMake ≥ 3.25
- LibRaw: `brew install libraw`
- Clone with submodules (metal-cpp):

```bash
git clone --recurse-submodules <repo-url>
```

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Use `-DCMAKE_BUILD_TYPE=Release` (in a separate folder such as `build-release/`) for timing runs.
Tests use [doctest](https://github.com/doctest/doctest). Run `./build/isp_tests` directly for its
per-case summary. Tests that need a raw file print `data missing, skipped` and still pass when
`data/` has no links, so the suite also runs on a fresh clone.

Build only through CMake. LibRaw's pkg-config flags include `-fopenmp`, which breaks a hand-written
`clang++ … $(pkg-config --libs libraw)` command. The linker warning
`ignoring duplicate libraries: '-lc++'` comes from the same file and is harmless.

## Tools

### `raw_peek`: look at the raw mosaic

```bash
./build/raw_peek data/DSC_9822.NEF build/mosaic.png                     # whole frame
./build/raw_peek data/DSC_9822.NEF build/mosaic_crop.png 3000 2000 64 64  # region x y w h
```

Writes an 8-bit grayscale PNG of the sensor values **before demosaic**. Each pixel is
`round(255 · √(value / max))`. Dividing by the image's maximum (5307 on DSC_9822) stretches the
range, and the square root brightens the linear data for display. Zoomed in, the crop shows the
2×2 RGGB checker. The output matches a rawpy (LibRaw) reference pixel for pixel: 0 mismatches over
all 7378 × 4924 pixels. Keep crop origins even so the crop keeps the RGGB phase.

## GPU (Metal)

GPU code uses [metal-cpp](https://github.com/apple/metal-cpp) from C++. `MetalContext`
(`src/gpu/metal_context.h`) owns the device and command queue and builds compute pipelines from the
`.metal` files in `shaders/`. Shaders are **compiled at run time** from source, so the offline Metal
toolchain isn't needed (build-time compilation comes in Milestone 3). Editing a kernel needs no
rebuild: rerun the program or the tests. A compile error is reported as an exception carrying the
Metal compiler's own message (`program_source:line:col: error: …`).

To check that no Objective-C temporaries leak outside an autorelease pool:

```bash
OBJC_DEBUG_MISSING_POOLS=YES ./build/isp_tests 2>&1 | grep -c "MISSING POOLS"
```

The expected count is 6, all from one test's direct `device()->name()` call. Around 50 means a
missing pool.

## Data

The raw files aren't in the repo. See [data/README.md](data/README.md) for what they are and how
to link them.

## Layout

| Path | Contents |
|---|---|
| `src/` | the pipeline library |
| `apps/` | command-line tools |
| `tests/` | unit and cross-check tests |
| `shaders/` | Metal kernels |
| `third_party/` | metal-cpp (submodule), doctest, stb_image_write |
| `docs/` | design, plan, learning notes, write-ups |

## Third-party code

[metal-cpp](https://github.com/apple/metal-cpp) (Apache-2.0) ·
[doctest](https://github.com/doctest/doctest) v2.5.3 (MIT) ·
[stb_image_write](https://github.com/nothings/stb) v1.16 (MIT / public domain) ·
[LibRaw](https://www.libraw.org/) (LGPL-2.1 / CDDL, linked dynamically)
