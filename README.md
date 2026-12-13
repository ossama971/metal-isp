# metal-isp

A camera **image signal processor (ISP) written from scratch in C++**: real 14-bit Bayer RAW files
from a Nikon D800 in, a finished sRGB image out. Every stage is built from the math, first as a
CPU reference and then on the **GPU with Metal**, and every GPU stage is checked against its CPU
twin. No `dcraw_process()`, no OpenCV: LibRaw is used only to unpack the sensor data.

> **Status:** Milestone 0 is done (tag `m0`): RAW loading, a raw-mosaic viewer, and a first Metal
> kernel that's verified against the CPU and timed. Next: Milestone 1, the full CPU reference
> pipeline.

## Results so far

**RAW loading.** `load_raw` reads the D800's visible 7378 × 4924 RGGB mosaic and its metadata
(black and white level, as-shot white balance, camera matrix, CFA pattern). The `raw_peek` viewer
built on it matches a rawpy (LibRaw) reference **pixel for pixel: 0 mismatches over all 36.3
million pixels**.

**First GPU kernel.** `invert_gpu` runs a Metal compute kernel (`out[i] = 1 − in[i]`, one GPU
thread per element) and is tested element by element against `invert_cpu`, on 1 000 003 elements
(a size chosen so it isn't a multiple of any threadgroup size). `gpu_hello` times both on one full
D800 frame, 36 329 272 floats (145.3 MB per buffer). Apple M3 Pro, macOS 27.2, medians of 5 runs,
GPU after one warm-up call:

| Build | CPU loop | GPU kernel | GPU call, wall-clock |
|---|---|---|---|
| Debug (`-O0`) | 299.00 ms | 4.29 ms | 240.66 ms |
| Release (`-O3`), run 1 | 4.03 ms | 2.19 ms | 30.72 ms |
| Release, run 2 | 4.15 ms | 2.78 ms | 31.14 ms |
| Release, run 3 | 3.92 ms | 4.11 ms | 32.58 ms |

What the numbers say:

- **The kernel is memory-bound.** Each call moves 290.6 MB (read + write). At 2.19 ms that's
  ~133 GB/s, about 88% of the M3 Pro's rated 150 GB/s memory bandwidth, so the kernel itself can't
  get much faster. The vectorized CPU loop reaches ~72 GB/s. The GPU wins by ~2× here, and in one
  run not at all: the GPU's clock varies, so the kernel time moves between ~2.2 and ~4.3 ms.
- **Debug timings mislead.** Without optimization the CPU loop is ~75× slower, while the GPU kernel
  is the same in both builds (Metal always compiles kernels optimized). All comparisons use Release.
- **The kernel is about a tenth of the call.** The other ~28 ms is allocating buffers, copying
  145 MB in and 145 MB out, and launching the job. Keeping images on the GPU from one stage to the
  next is what will make the GPU pay off in the full pipeline.

## Pipeline

| Stage | Method | CPU | GPU (Metal) |
|---|---|---|---|
| Unpack RAW | LibRaw (decoding only) | done | — |
| Black / white level | metadata, verified on a dark frame | planned | planned |
| White balance | as-shot, gray patch, gray world | planned | planned |
| Demosaic | bilinear, Malvar–He–Cutler (2004) | planned | planned |
| Color correction | camera RGB → XYZ → linear sRGB | planned | planned |
| Tone and output | exposure, global tone curve, sRGB encoding | planned | planned |

## Roadmap

| # | Milestone | Status |
|---|---|---|
| 0 | Setup, RAW loading, first Metal kernel with CPU check and timing | **done** |
| 1 | CPU reference pipeline: RAW → sRGB, each stage checked against reference numbers | next |
| 2 | Image-quality toolkit: ΔE2000 on a ColorChecker against the camera's own JPEG, SSIM, noise | planned |
| 3 | Port every stage to Metal, matching the CPU within tolerance, with per-stage benchmarks | planned |
| 4 | GPU optimization: kernel fusion, threadgroup-memory tiling, half precision, with profiler evidence | planned |
| 5 | Local tone mapping on the GPU (local Laplacian filters or bilateral grid), scored with TMQI | planned |
| 6 | *Optional:* live viewer with sliders, re-processing the full frame on the GPU | planned |
| 7 | Burst align and merge (HDR+-style), measured noise reduction vs a single frame | planned |
| 8 | CUDA port of key kernels, with a Metal vs CUDA comparison | planned |
| 9 | *Optional:* camera spectral sensitivities from a narrowband sweep | planned |

## Requirements

- macOS on Apple silicon, Xcode (for the Metal framework), CMake ≥ 3.25
- LibRaw: `brew install libraw`
- Clone with submodules (metal-cpp):

```bash
git clone --recurse-submodules https://github.com/ossama971/metal-isp.git
```

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

For timing, use a separate Release build:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

Tests use [doctest](https://github.com/doctest/doctest). Run `./build/isp_tests` directly for its
per-case summary. Tests that need a raw file print `data missing, skipped` and still pass when
`data/` is empty, so the suite also runs on a fresh clone.

Build only through CMake. LibRaw's pkg-config flags include `-fopenmp`, which breaks a hand-written
`clang++ … $(pkg-config --libs libraw)` command. The linker warning
`ignoring duplicate libraries: '-lc++'` comes from the same file and is harmless.

## Tools

### `raw_peek`: look at the raw mosaic

```bash
./build/raw_peek data/DSC_9822.NEF build/mosaic.png                       # whole frame
./build/raw_peek data/DSC_9822.NEF build/mosaic_crop.png 3000 2000 64 64  # region x y w h
```

Writes an 8-bit grayscale PNG of the sensor values **before demosaic**. Each pixel is
`round(255 · √(value / max))`. Dividing by the image's maximum stretches the range, and the square
root brightens the linear data for display. Zoomed in, a crop shows the 2×2 RGGB checker. Keep crop
origins even so the crop keeps the RGGB phase.

### `gpu_hello`: CPU vs GPU timing

```bash
./build-release/gpu_hello
```

Prints the CPU time, the GPU kernel time (`GPUEndTime − GPUStartTime`), the wall-clock time of the
whole GPU call, and whether the two results match exactly. The table above comes from it.

## How the GPU code works

GPU code uses [metal-cpp](https://github.com/apple/metal-cpp) from C++. `MetalContext`
(`src/gpu/metal_context.h`) owns the device and command queue and builds compute pipelines from the
`.metal` files in `shaders/`. Shaders are **compiled at run time** from source, so the offline Metal
toolchain isn't needed. Editing a kernel needs no rebuild: rerun the program or the tests. A
compile error is reported as an exception carrying the Metal compiler's own message
(`program_source:line:col: error: …`).

Metal objects are reference-counted. Owned objects live in `NS::SharedPtr`, and every function that
encodes GPU work opens an autorelease pool. To check that no temporaries leak:

```bash
OBJC_DEBUG_MISSING_POOLS=YES ./build/isp_tests -tc="invert_gpu matches*" 2>&1 | grep -o "class [^ ]*" | sort | uniq -c
OBJC_DEBUG_MISSING_POOLS=YES ./build/gpu_hello 2>&1 | grep -c "MISSING POOLS"
```

Expected: `6 class AGXG15SDevice` and nothing else for the test (it comes from destroying the
`MetalContext` at the end of the test, and is harmless), and `0` for `gpu_hello`. A class name with
`CommandBuffer` or `ComputeContext` in it means a function that encodes GPU work has no pool.

## Data

The raw files aren't in the repo: they're my own Nikon D800 shots (a ColorChecker in a D65 viewing
booth, a dark frame, and the camera's JPEGs for comparison), 12–39 MB each. See
[data/README.md](data/README.md) for what they are and how they're linked. Any D800 NEF works with
the tools. The tests that need the data skip themselves without it.

## Layout

| Path | Contents |
|---|---|
| `src/` | the pipeline library (`isp_core`) |
| `src/gpu/` | Metal context and GPU stages |
| `apps/` | command-line tools (`raw_peek`, `gpu_hello`) |
| `tests/` | unit and cross-check tests |
| `shaders/` | Metal kernels |
| `third_party/` | metal-cpp (submodule), doctest, stb_image_write |

## License

[MIT](LICENSE) © 2026 Osama Mohamed Badawi.

Third-party code keeps its own license:
[metal-cpp](https://github.com/apple/metal-cpp) (Apache-2.0) ·
[doctest](https://github.com/doctest/doctest) v2.5.3 (MIT) ·
[stb_image_write](https://github.com/nothings/stb) v1.16 (MIT / public domain) ·
[LibRaw](https://www.libraw.org/) (LGPL-2.1 / CDDL, linked dynamically)
