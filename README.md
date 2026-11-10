# metal-isp

A camera image signal processor (ISP) written from scratch in C++. It takes **real Bayer RAW files**
from a Nikon D800 to a finished sRGB image, first as a CPU reference and then on the **GPU with
Metal**. Each stage is checked against reference numbers and, eventually, scored with objective
image-quality metrics.

> **Status:** early work in progress, Milestone 0 (project setup and first GPU kernel). Done so
> far: build system, test framework, and the core image types (`Mosaic`, `RgbImage`).

## Pipeline

| Stage | Method | CPU | GPU (Metal) |
|---|---|---|---|
| Unpack RAW | LibRaw (decoding only) | planned | — |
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
per-case summary.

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
