# metal-isp

A camera image signal processor (ISP) written from scratch in C++. It takes **real Bayer RAW files**
from a Nikon D800 to a finished sRGB image, first as a CPU reference and then on the **GPU with
Metal**. Each stage is checked against reference numbers and, eventually, scored with objective
image-quality metrics.

> **Status:** Milestone 0 (project setup and first GPU kernel) is done (tag `m0`). Done so far:
> build system, test framework, the core image types (`Mosaic`, `RgbImage`), a RAW loader
> (`load_raw`) that reads the D800's visible 7378 × 4924 Bayer mosaic and its metadata (black and
> white level, as-shot white balance, camera matrix, CFA pattern) through LibRaw, a PNG writer,
> `raw_peek`, a viewer for the raw mosaic, a Metal context (`MetalContext`) that compiles kernels
> from `shaders/` at run time, and a first GPU kernel (`invert`) checked element by element
> against a CPU version and timed. Next: Milestone 1, the CPU reference pipeline.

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

### `gpu_hello`: first GPU numbers

`invert_gpu` (`src/gpu/invert.h`) runs the `invert` kernel (`out[i] = 1 − in[i]`, one GPU thread per
element) on shared-storage buffers and returns the result. Its CPU twin `invert_cpu` is the
reference: the tests require all 1 000 003 elements to match exactly (a size chosen so it isn't a
multiple of any threadgroup size). `gpu_hello` times both on one full D800 frame, 36 329 272 floats
(145.3 MB per buffer):

```bash
./build/gpu_hello                 # Debug build
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target gpu_hello
./build-release/gpu_hello         # Release build: use these numbers
```

Measured on an M3 Pro (macOS 27.2), medians of 5 runs, GPU after one warm-up call:

| Build | CPU invert | GPU kernel | GPU call, wall-clock |
|---|---|---|---|
| Debug (`-O0`) | 299.00 ms | 4.29 ms | 240.66 ms |
| Release (`-O3`), run 1 | 4.03 ms | 2.19 ms | 30.72 ms |
| Release, run 2 | 4.15 ms | 2.78 ms | 31.14 ms |
| Release, run 3 | 3.92 ms | 4.11 ms | 32.58 ms |

What the numbers say:

- **`invert` is memory-bound.** Each call moves 290.6 MB (read + write). At 2.19 ms that's
  ~133 GB/s, about 88% of the M3 Pro's rated 150 GB/s, so the kernel can't get much faster. The
  optimized CPU loop reaches ~72 GB/s. The GPU wins only by ~2× here, and sometimes not at all: the
  GPU's clock speed varies, so the kernel time moves between ~2.2 and ~4.3 ms.
- **Debug timings mislead.** Unoptimized, the CPU loop is ~75× slower. The GPU kernel is the same
  in both builds, because Metal always compiles kernels with optimization.
- **The kernel is about a tenth of the call.** The remaining ~28 ms of wall-clock is making
  buffers, copying 145 MB in and 145 MB out, and launching the job. Keeping images on the GPU
  between stages (Milestone 3) is what makes the GPU pay off.

### Checking for autorelease leaks

To check that no Objective-C temporaries leak outside an autorelease pool:

```bash
OBJC_DEBUG_MISSING_POOLS=YES ./build/isp_tests -tc="invert_gpu matches*" 2>&1 | grep -o "class [^ ]*" | sort | uniq -c
OBJC_DEBUG_MISSING_POOLS=YES ./build/gpu_hello 2>&1 | grep -c "MISSING POOLS"
```

Expected: `6 class AGXG15SDevice` and nothing else for the test (it comes from destroying the
`MetalContext` at the end of the test, and is harmless), and `0` for `gpu_hello`. A class name with
`CommandBuffer` or `ComputeContext` in it means a function that encodes GPU work has no pool.
Don't go by the total count: a missing pool actually *lowers* it.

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
