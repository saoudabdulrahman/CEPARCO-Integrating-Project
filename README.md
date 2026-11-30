# CEPARCO Integrating Project — Group 7

## Performance Analysis of Planar-Float and Direct Packed-BMP AVX2 Implementations for Image Grayscale Conversion

**Course:** CEPARCO — Integrating Project  
**Group members:** Abdulrahman, Lim, Lopez, Nicolas  
**Current milestone:** Week 13 - Final Project

---

# Final Project Report

## I. Introduction

### Background

Grayscale conversion is widely used in photography, document scanning and computer vision, and because it applies the same weighted calculation to every pixel independently, it is well suited to SIMD parallelism. Optimized SIMD routines already exist in libraries such as OpenCV and the Simd Library. Therefore, this study investigates how the memory representation of the input affects SIMD grayscale performance. An uncompressed 24-bit BMP stores pixels as interleaved blue, green and red bytes, with each row padded to a four-byte boundary. Consequently, two AVX2 strategies are examined. First, the planar-float approach separates the channels into single-precision arrays, which simplifies vector arithmetic but adds preprocessing time and temporary memory. Second, the direct packed-BMP approach processes the interleaved bytes directly. As a result, it avoids that overhead, but it needs extra shuffle instructions to separate and reassemble the channels. Both are implemented in NASM and compared against a sequential C reference that uses the same formula and rounding rule, so their outputs can be checked for exact byte-level equality.

This study is guided by the following research question:

**How does processing data as planar floating-point channels compare with processing 24-bit packed BMP pixels directly, in both AVX2 kernel execution time and complete in-memory grayscale conversion?**

### Project Objectives

The general objective is to analyze and compare the performance of sequential and SIMD-based grayscale conversion implementations. The specific objectives are:

1. Implement a Sequential C grayscale converter as the correctness and performance reference.
2. Implement Planar-Float C and NASM AVX2 grayscale conversion.
3. Develop a Direct Packed-BMP NASM AVX2 kernel for complete grayscale conversion.
4. Verify identical grayscale outputs across the implementations for the tested inputs.
5. Test BMP row padding, orientation, scalar-tail handling, and packed-memory boundaries.
6. Measure execution time and speedup using repeated benchmark trials.
7. Evaluate additional temporary-memory requirements.
8. Determine which implementation performs most efficiently under the documented experimental conditions.

## II. System Design and Implementation

### Architecture

The program is a Windows x64 command-line application. Its processing pipeline consists of the following stages:

1. Read the BMP file and validate its metadata.
2. Determine the image width, height, row stride, and pixel-data location.
3. Execute the selected grayscale implementation.
4. Generate a complete 24-bit grayscale BGR output.
5. Save the output BMP file.

<img width="550" height="555" alt="image" src="https://github.com/user-attachments/assets/8f0fa7b1-136a-46ae-96c0-48e005bbbdfd" />

### Grayscale Formula

```text
Y = ((0.299f × R) + (0.587f × G)) + (0.114f × B)
```

All implementations use single-precision arithmetic in this order, clamp the result to 0 to 255, round to nearest with ties-to-even, and write the value to all three output channels. Sequential C is the reference for byte-for-byte comparison.

### Implementations

**Sequential C** processes the image pixel by pixel with no intermediate channel arrays.

**Planar-Float C** copies the BGR data into three float arrays (one per channel) and computes grayscale from them, which costs extra memory and a full-image pass.

**Planar-Float NASM AVX2** computes grayscale on the float arrays eight pixels at a time in 256-bit YMM registers. Its stages are:

1. Extract the B, G, and R channels into floating-point arrays.
2. Load eight corresponding values from each channel.
3. Perform the weighted grayscale calculation using SIMD instructions.
4. Convert the results into grayscale output bytes.
5. Handle remaining pixels and assemble the final packed BGR output.

**Direct Packed-BMP NASM AVX2** (`src/packed_gray.asm`) was the main final-milestone work. It processes the original interleaved data in groups of eight pixels (exactly 24 bytes) with no full-image channel arrays:

1. Safely load the 24-byte group of packed BGR pixels.
2. Extract the corresponding color-channel values using SIMD operations.
3. Convert the channel values for the weighted grayscale computation.
4. Calculate the eight grayscale intensities.
5. Apply the required rounding and conversion rules.
6. Repack and write exactly 24 grayscale output bytes.

Leftover pixels that are widths not divisible by eight are handled by scalar code. The C wrapper `grayscale_packed_avx2()` in `src/grayscale.c` handles row boundaries, BMP padding and orientation.

<img width="586" height="586" alt="image" src="https://github.com/user-attachments/assets/26c782f4-7a82-40f9-8e07-055239acd57b" />

### Project Structure

```text
src/
  main.c                  Command-line interface and execution modes
  bmp.c                   BMP reading, validation, and writing
  grayscale.h             Shared definitions and function declarations
  grayscale.c             Sequential C, planar C, and AVX2 integration (incl. packed wrapper and scalar tail)
  benchmark.c             Timing and temporary-memory measurements
  packed_check.c          Packed extraction and guarded-boundary checks
  planar_avx2.asm         Eight-pixel planar-float grayscale kernel
  packed_extract.asm      Packed-BGR channel extraction (Week 10 prototype)
  packed_gray.asm         Direct packed-BMP AVX2 grayscale kernel

tests/
  test_grayscale.py       BMP and sequential conversion tests
  test_planar.py          Planar C correctness tests
  test_avx2.py            Planar NASM AVX2 correctness tests
  test_benchmark.py       Benchmark interface and reporting tests
  test_extract.py         Packed extraction and boundary tests
  test_packed_gray.py     Direct packed-BMP AVX2 correctness tests
  create_bench_inputs.py  Generate benchmark BMP inputs
  collect_benchmarks.py   Collect benchmark summary and sample CSVs

results/                  Benchmark CSVs, environment notes and test logs
screenshots/              Figures and execution screenshots
build.bat                 Build for Windows x64
test_all.bat              Run all automated test suites
TESTING_GUIDE.md          Detailed setup, testing, and troubleshooting
```

## III. Design Methodology

1. **Baseline:** BMP I/O and Sequential C conversion set the reference behavior for formats, padding and orientation.
2. **Initial SIMD:** Planar-Float NASM AVX2 was verified against Sequential C. By Week 10 a packed-BGR extraction prototype could extract channels from eight pixels but did not yet compute grayscale.
3. **Final kernel:** The prototype was extended into the complete Direct Packed-BMP kernel (extraction, grayscale, rounding, packed output) and added as the `--packed-avx2` mode.
4. **Integration:** The wrapper, build script, extended tests and benchmarks were updated, with attention to safe memory access, padding, and widths that do not align with SIMD groups.
5. **Verification-driven:** Outputs were compared with Sequential C and boundary behavior checked before any timing was taken.

## IV. Testing and Verification

### Automated Correctness Testing

Run all suites with `test_all.bat`. The final run reported:

| Test category | Passing cases |
|---|---:|
| BMP input/output validation | 14 |
| Planar-Float C comparison | 44 |
| Planar NASM AVX2 comparison | 90 |
| Packed extraction | 78 |
| Direct Packed-BMP AVX2 comparison | 140 |
| **Total** | **366** |

The benchmark test suite also passed its interface, timing, equality, and memory-reporting checks.

```text
PASS: 14 BMP test cases
PASS: 44 planar-float C cases
PASS: 90 NASM planar AVX2 cases
PASS: benchmark CLI and measurements
PASS: 78 packed extraction cases
PASS: 140 direct packed-BMP AVX2 cases
All test suites passed.
```

### Output and Boundary Verification

Optimized outputs are compared byte for byte against Sequential C. As a manual check on the 641 × 479 image, binary comparison showed no differences for either Planar AVX2 or Direct Packed-BMP AVX2. The tests cover scanline padding, positive and negative heights, widths not divisible by eight, channel edge values and SIMD block boundaries.

<img width="760" height="439" alt="image" src="https://github.com/user-attachments/assets/823ad13b-4a86-4d99-acc8-a6b0bc368b34" />

### Guarded-Memory Testing

A guarded-page test verified that the packed kernel's 24-byte loads and stores stay inside the intended regions at the tested boundaries. Passing the tests does not establish formal memory safety for all inputs.

<img width="721" height="73" alt="image" src="https://github.com/user-attachments/assets/00851f11-be60-468d-ab3f-430d93411ea1" />

## V. Experimental Setup and Benchmarking

### Environment

| Component | Configuration |
|---|---|
| Processor | AMD Ryzen 7 8845HS |
| Integrated graphics | AMD Radeon 780M |
| Operating system | Windows 11 Home Single Language, x64 |
| Operating system build | 26200.9974 |
| Reported physical memory | 13.75 GB |
| Compiler | Microsoft Visual C++ 19.44.35229 |
| Assembler | NASM 3.02 |
| Compiler settings | `/O2 /fp:precise /Qvec-report:2` |
| Power plan | Balanced |

### Benchmark Inputs

| Resolution | Pixel count |
|---|---:|
| 640 × 480 | 307,200 |
| 1280 × 720 | 921,600 |
| 1920 × 1080 | 2,073,600 |
| 3840 × 2160 | 8,294,400 |
| 641 × 479 | 307,039 |

The odd-width 641 × 479 image exercises non-vector-aligned widths and row padding.

### Procedure and Metrics

The final merged version was benchmarked with 5 warm-up runs and 30 measured runs per configuration. The **primary measurement is complete in-memory conversion**: packed BMP pixel data in, complete grayscale BGR output out, including copying, channel extraction, temporary allocations, computation and output preparation. Disk I/O is excluded. A separate **kernel-only** measurement times the planar kernel on prepared float channels and is reported separately because it excludes preprocessing and packing.

Reported metrics are mean, median, standard deviation, minimum and maximum time, speedup, and temporary memory, where `Speedup = Mean baseline time / Mean optimized time`.

## VI. Results and Performance Analysis

### Complete In-Memory Conversion Time

| Resolution | Sequential C (ms) | Planar AVX2 (ms) | Packed AVX2 (ms) |
|---|---:|---:|---:|
| 640 × 480 | 6.647 | 2.794 | 0.258 |
| 1280 × 720 | 20.117 | 7.547 | 0.969 |
| 1920 × 1080 | 47.663 | 13.630 | 1.688 |
| 3840 × 2160 | 191.023 | 68.226 | 8.651 |
| 641 × 479 | 6.874 | 2.188 | 0.261 |

*Means of 30 measured executions per configuration.*

<img width="710" height="284" alt="image" src="https://github.com/user-attachments/assets/c06f54c3-4e28-4100-8daa-b7d0652f4b8e" />

### Speedup

| Resolution | Packed vs Sequential C | Packed vs Planar AVX2 |
|---|---:|---:|
| 640 × 480 | 25.77× | 10.83× |
| 1280 × 720 | 20.77× | 7.79× |
| 1920 × 1080 | 28.23× | 8.07× |
| 3840 × 2160 | 22.08× | 7.89× |
| 641 × 479 | 26.32× | 8.38× |

Direct Packed-BMP AVX2 was the fastest at every resolution. Planar-Float AVX2 outperformed Sequential C but remained slower than the packed version. These results apply only to the tested implementations and hardware using the given inputs and do not represent a universal SIMD speedup.

### Temporary Memory

| Implementation | Additional bytes per pixel |
|---|---:|
| Sequential C | 0 |
| Planar-Float C | 12 |
| Planar-Float NASM AVX2 | 13 |
| Direct Packed-BMP NASM AVX2 | 0 |

With N image pixels, Planar-Float C needs about 12N bytes (three float arrays) and Planar-Float AVX2 about 13N (plus a gray staging buffer). At 3840 × 2160 that is about 107.83 MB for Planar-Float AVX2 versus none for the packed version. Common BMP input/output buffers are excluded.

### Interpretation

The planar path must convert interleaved data into float arrays and then repack the grayscale bytes, adding memory allocation and memory traffic. The packed path avoids these stages, which likely explains its lower times. However, the benchmark does not isolate each factor and profiling would be needed to determine their individual impact. Timing varies with CPU frequency and OS scheduling as well as background load, so 30 runs per configuration were collected. The ordering of the implementations remained consistent across resolutions, but exact speedups apply only to the recorded environment. Kernel-only and complete-conversion results measure different aspects of performance and are not compared directly. The analysis focuses on complete-conversion results.

## VII. Challenges, Limitations, and AHA Moments

### AHA Moments / Key Learnings

1. **Kernel speed is not overall speed.** Fast vector arithmetic did not make the planar pipeline fast; extraction, allocation and repacking still dominated.
2. **Data layout matters.** Planar arrays simplify the math but cost memory and passes; direct packed processing is harder to write but avoids intermediate storage.
3. **SIMD memory access must be exact.** Eight 24-bit pixels are 24 bytes, not 32, so a careless full-width load could read out of bounds. Bounded loads and guarded-page tests addressed this.
4. **Numerical consistency is required.** Byte-for-byte equality needed the same evaluation order and rounding in C and assembly.

### Limitations

1. Only uncompressed 24-bit BMP images are supported.
2. Measurements come mainly from one AVX2-capable Windows x64 laptop; other CPUs, memory systems, operating systems and compilers may differ.
3. Benchmark inputs were generated test images, not a variety of real photographs.
4. The causes of the speed difference were not isolated; profiling is needed.
5. The tests cover the exercised cases and do not prove the absence of all defects.

## VIII. Conclusion and Recommendations

The Direct Packed-BMP NASM AVX2 kernel was completed, integrated and tested. The final implementation passed 366 correctness cases and the guarded-memory test. Its output also matched Sequential C byte for byte across the tested inputs. It achieved the lowest mean complete-conversion time at all five resolutions without requiring full-image intermediate arrays. These results highlight how reducing data-preparation overhead and intermediate memory usage can be just as important as optimizing the arithmetic kernel. Future work includes testing additional AVX2 processors and supporting more image formats as well as conducting detailed profiling and exploring other SIMD optimizations.

## IX. AI-Use Disclosure and Group Contributions

ChatGPT was used for debugging guidance, test design, benchmarking-script development, and technical explanations. The group reviewed the suggestions, integrated the relevant code, ran the program on the documented Windows x64 environment, and performed its own correctness and benchmark verification.

## Screenshots of Program Execution

<img width="722" height="637" alt="image" src="https://github.com/user-attachments/assets/34645158-b026-4dc3-9f07-824aeef71d95" />
<img width="718" height="104" alt="image" src="https://github.com/user-attachments/assets/65b1cf63-a699-4dd8-a9f2-a91c0062d75e" />
<img width="719" height="38" alt="image" src="https://github.com/user-attachments/assets/6ae4c52b-3a16-4e64-a94e-920bebca1c5f" />
<img width="647" height="375" alt="image" src="https://github.com/user-attachments/assets/dd736c51-c9a4-49cd-9a8a-a33e760071d3" />
<img width="713" height="247" alt="image" src="https://github.com/user-attachments/assets/59089c01-c47e-414f-8f80-8e42b8ff7cc1" />

---

# Mid-Milestone Report

## Overview

This project studies grayscale conversion of uncompressed 24-bit BMP images using sequential C and SIMD implementations written in NASM for x86-64 AVX2. The study evaluates whether the performance benefits of vectorized grayscale computation outweigh the costs of extracting image channels, allocating temporary storage, and preparing the output.

The Week 10 implementation includes:

- A sequential C grayscale reference implementation.
- A planar-float C grayscale implementation.
- A planar-float NASM AVX2 grayscale kernel that processes eight pixels per vector iteration, with remaining pixels handled in C.
- An initial direct packed-BGR NASM AVX2 prototype that extracts the channels of eight packed 24-bit pixels. **This prototype does not yet perform complete grayscale conversion.**

The primary performance metric is **complete in-memory conversion**, from packed BMP pixel data already loaded into memory to a grayscale BGR output buffer. Prepared-float **kernel-only** timing is reported separately and must not be interpreted as full application speedup. Disk file I/O is excluded from these measurements.

## Project Structure

```text
src/
  main.c                  Command-line interface and program entry point
  bmp.c                   BMP reading, validation, and writing
  grayscale.h             Shared definitions and function declarations
  grayscale.c             Sequential C, planar C, and AVX2 integration
  benchmark.c             Timing and temporary-memory measurements
  packed_check.c          Packed extraction and boundary-safety checks
  planar_avx2.asm         Eight-pixel planar-float grayscale kernel
  packed_extract.asm      Eight-pixel packed-BGR channel extraction prototype

tests/
  test_grayscale.py       BMP and sequential conversion tests
  test_planar.py          Planar C correctness tests
  test_avx2.py            Planar NASM AVX2 correctness tests
  test_benchmark.py       Benchmark interface and reporting tests
  test_extract.py         Packed extraction and boundary tests
  create_bench_inputs.py  Generate benchmark BMP inputs
  collect_benchmarks.py  Collect benchmark summary and sample CSVs

results/
  benchmark_results_new.csv
  benchmark_results_new_samples.csv

build.bat                 Build for Windows x64
test_all.bat             Run the five automated test suites
TESTING_GUIDE.md          Detailed setup, testing, and troubleshooting
```

## Grayscale Conversion Rule

Each 8-bit B, G, and R channel value is converted to single-precision floating point. The intended computation is:

```text
Y = ((0.299f * R) + (0.587f * G)) + (0.114f * B)
```

The result is clamped to the range `[0, 255]` and rounded to the nearest integer using ties-to-even rounding. The grayscale byte is written to all three B, G, and R output channels.

The supported input format is **uncompressed 24-bit Windows BMP**, including row padding and both positive-height and negative-height image layouts. The automated comparisons verify byte-for-byte agreement for the tested inputs; a complete proof of equivalence for all valid inputs remains future work.

## Requirements

- Windows x64 and an AVX2-capable processor
- Microsoft Visual Studio 2022 C/C++ Build Tools or Community edition
- **x64 Native Tools Command Prompt for VS 2022**
- NASM assembler
- Python 3

### Documented test environment

| Component | Configuration |
|---|---|
| Processor | AMD Ryzen 7 8845HS with Radeon 780M Graphics |
| Operating system | Windows 11 Home Single Language, build 26200.9974 |
| System-reported physical memory | 13.75 GB |
| C compiler | MSVC 19.44.35229 (x64) |
| Assembler | NASM 3.02 |
| Compiler options | `/O2 /fp:precise /Qvec-report:2` |
| Active Windows power plan | Balanced |

## Build and Run

Open **x64 Native Tools Command Prompt for VS 2022**, change to the repository directory, then run:

```bat
build.bat
```

A successful build ends with:

```text
Build successful: grayscale.exe
```

Compiler `C5001` and `C5002` messages are informational vectorization diagnostics, not build errors.

To create sample inputs and compare the implemented conversion modes:

```bat
python tests\create_bench_inputs.py
grayscale.exe benchmark_inputs\640x480.bmp demo_sequential.bmp
grayscale.exe --planar benchmark_inputs\640x480.bmp demo_planar_c.bmp
grayscale.exe --avx2 benchmark_inputs\640x480.bmp demo_planar_avx2.bmp
```

See [TESTING_GUIDE.md](TESTING_GUIDE.md) for additional examples.

## Correctness Testing

Run all five automated test suites:

```bat
test_all.bat
```

A recorded Windows x64 execution of the local Week 10 implementation produced:

```text
PASS: 14 BMP test cases; padding, orientation, and pixel colors verified.
PASS: 44 cases; planar-float C output matches sequential C byte-for-byte.
PASS: 90 cases; NASM planar AVX2 output matches sequential C byte-for-byte.
PASS: benchmark CLI, 30-run measurements, equality checks, and memory report.
PASS: 78 BMP extraction cases plus guarded boundary load.
All Week 10 test suites passed.
```

This corresponds to **226 correctness cases** across the four counted suites, plus benchmark-framework and protected-boundary checks. The counts represent test cases, not necessarily distinct image files. The protected-boundary test checks the implemented load scenario, not universal memory safety.

These results were obtained from the local Week 10 project folder. Re-run `build.bat` and `test_all.bat` on the exact final GitHub version before submission to confirm that the archived and submitted files produce the same results.

To save a test log:

```bat
test_all.bat > results\test_results.txt 2>&1
```

## Benchmarking

Benchmark one input image with 30 measured iterations:

```bat
grayscale.exe --bench benchmark_inputs\640x480.bmp 30
```

Collect measurements for the five benchmark resolutions:

```bat
python tests\collect_benchmarks.py grayscale.exe 30 results\benchmark_results_new.csv
```

The collector also generates `results\benchmark_results_new_samples.csv`.

The repository includes **25 benchmark summary rows** and **750 timing samples** from the recorded Windows session. Each configuration used five warm-up iterations and 30 timed iterations. The results cover five resolutions and distinguish:

1. **Complete in-memory conversion:** sequential C, planar C, and planar NASM AVX2, including applicable channel extraction, scratch allocations, grayscale processing, and output preparation.
2. **Prepared-float kernel-only computation:** scalar C and NASM AVX2 computation on already separated float arrays, excluding extraction, repacking, and allocation.

### Preliminary complete-conversion results

| Resolution | Sequential C mean (ms) | Planar C mean (ms) | Planar AVX2 mean (ms) | AVX2 speedup |
|---|---:|---:|---:|---:|
| 640 × 480 | 5.06 | 6.96 | 2.90 | 1.75× |
| 1280 × 720 | 15.66 | 21.97 | 9.61 | 1.63× |
| 1920 × 1080 | 34.24 | 42.29 | 15.36 | 2.23× |
| 3840 × 2160 | 138.28 | 172.12 | 66.50 | 2.08× |
| 641 × 479 | 4.93 | 6.38 | 2.40 | 2.06× |

Speedup is calculated as `sequential C time / planar AVX2 time` for the complete-conversion measurements. These preliminary results come from one benchmark session and are subject to timing variation. They **do not** represent a comparison with a completed direct packed-BMP grayscale implementation.

## Temporary Memory

For `N = image width × absolute image height`:

- Sequential C uses **0 additional image-sized scratch bytes**.
- Planar C uses **12N bytes** for three float channel arrays.
- Planar NASM AVX2 uses **13N bytes**, including the float arrays and an N-byte grayscale staging buffer.

These figures exclude shared BMP input/output buffers, allocation overhead, and benchmark-only data. The complete packed-BMP grayscale implementation's memory requirements remain to be measured.

## Week 10 Status and Week 13 Plan

**Completed and tested for the Week 10 prototype:**

- Reading, validating, and writing 24-bit BMP images.
- Sequential C and planar C grayscale conversion.
- Planar-float NASM AVX2 grayscale processing and C tail handling.
- Initial safe packed-BGR SIMD channel extraction.
- Automated correctness, benchmark-framework, and guarded-boundary tests.
- Preliminary complete-conversion and kernel-only benchmarks.

**Remaining for Week 13:**

- Complete the direct packed-BMP AVX2 grayscale conversion path.
- Verify identical arithmetic and output, including additional edge and memory-boundary cases.
- Benchmark all completed implementations using equivalent packed-input-to-packed-output boundaries.
- Repeat performance sessions under documented conditions and report variability and memory overhead.

## AI Assistance and Kernel Authorship

ChatGPT was used to help prepare minor initial C implementation examples, automated tests, suggested benchmarking code, debugging guidance, analysis, and minor documentation. The group compiled, executed, tested, and benchmarked the current project implementation on Windows x64.

**The current NASM kernels are prototypes.** Passing correctness tests confirms their observed behavior on tested inputs. The group independently implemented, reviewed, and documented its submitted assembly kernels.

## References

- [OpenCV — Color Conversions](https://docs.opencv.org/4.13.0/de/d25/imgproc_color_conversions.html)
- [Simd Image Processing Library](https://github.com/ermig1979/Simd)
- [Intel 64 and IA-32 Architectures Software Developer's Manuals](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html)
- [Microsoft Learn — BITMAPINFOHEADER](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader)

## Project Videos

- [Original video pitch](https://drive.google.com/file/d/1lUj4cKhRb9e4dU-IyHioNdkyP3rqXDsl/view)
- [Revised video pitch](https://drive.google.com/file/d/1oaG3sUWaKnIROWXJ6y1eRCfXm2TA-yw_/view?usp=sharing)
- [Week 10 demonstration video link](https://drive.google.com/file/d/1PzqQglrg3QWC3D0TMigBhStxQMGcD6Iy/view?usp=sharing)
- [Week 13 demonstration video link](https://drive.google.com/file/d/1g_H5g-xCJ97ccEhvdsvHISqvVHLc3puh/view?usp=sharing)

---

# Project Proposal

## Abstract

Grayscale conversion applies the same weighted calculation to every pixel, making it suitable for data-level parallelism. Direct AVX2 grayscale implementations already exist, but their performance can depend strongly on how input pixels are laid out in memory. The project proposes a controlled comparison of three implementations: a **sequential C** reference, a **planar-float** SIMD kernel working on separated color arrays, and a **direct packed-BMP** SIMD kernel reading interleaved BGR bytes without building full planar-float arrays. All three share one grayscale formula and byte-conversion rule, support uncompressed 24-bit BMPs such as padding, both orientations, widths not divisible by eight, and are measured for both kernel time and complete in-memory processing across several resolutions.

## 1. Description of the Proposed Project

24-bit BMPs store interleaved BGR bytes with row padding. Separating the channels simplifies AVX2 float arithmetic but adds preprocessing time and memory. The project asks whether the simpler arithmetic outweighs those costs.

**Research question:** How does processing data as planar floating-point channels compare with processing 24-bit packed BMP pixels directly, both in AVX2 kernel execution time and complete in-memory grayscale conversion?

**Objectives**

1. Implement a correct sequential C grayscale conversion.
2. Develop two NASM SIMD kernels (planar-float and direct packed-BMP).
3. Define consistent byte-level conversion and verification criteria.
4. Support row padding, image orientation and widths that are not multiples of eight.
5. Analyze SIMD speedup, data representation and preprocessing overhead across resolutions.

### A. Inputs

- Uncompressed 24-bit Windows BMP (`BI_RGB`). Headers, dimensions, color depth, compression type and pixel-buffer bounds are validated; unsupported formats are rejected.
- Row stride: `4 * ceil(3W / 4)`. Positive height = bottom-up, negative height = top-down; logical pixel positions are preserved.
- Resolutions: 640 × 480, 1280 × 720, 1920 × 1080, 3840 × 2160.
- Small test widths 1, 7, 8, 9, 13, 17 (padding, memory boundaries, leftover pixels) and color patterns (red, green, blue, black, white, gray gradients).

### B. Proposed Process

- Formula: `Y = 0.299R + 0.587G + 0.114B`, single-precision in the same calculation order in all implementations.
- The result is clamped to 0–255 and **rounded to nearest, ties to even** (no truncation), then written to the B, G and R output channels.
- The BMP is read into memory once. Sequential C works on BGR directly; planar-float first separates channels into float arrays; direct packed-BMP computes from the interleaved bytes without full channel arrays. Both SIMD versions process complete 8-pixel groups and handle leftover pixels separately.

**i. Processes parallelized with SIMD.** The per-pixel grayscale calculation. Planar-float loads eight 32-bit floats per channel into 256-bit YMM registers; direct packed-BMP extracts and rearranges the color components itself, avoiding the preprocessing but needing extra shuffle instructions.

**ii. Existing implementations and related work.** OpenCV (`cvtColor`) and the Simd Library (SSE/AVX/AVX2) already provide optimized grayscale conversion. This project does **not** claim a new algorithm. Its contribution is a reproducible comparison of how data layout, preprocessing and SIMD execution affect performance. Both kernels are written by hand in NASM.

**iii. Plan for parallelizing.**

1. C BMP reader/writer with validation.
2. Sequential C implementation, checked against hand-calculated pixels.
3. Planar channel extraction and NASM YMM kernel.
4. Separate direct packed-BMP NASM kernel with no full planar arrays.
5. Boundary handling for widths not divisible by eight; check both orientations.
6. Compare outputs and measure performance across resolutions.

**Correctness protocol.** Exact byte-for-byte equality between sequential C and both SIMD outputs, recording mismatch count, mismatch percentage and maximum byte difference. Differences of up to one level, if any, are recorded separately and are not counted as exact matches. Padding bytes are excluded from the pixel comparison.

**Performance protocol.**

- Two categories: **kernel-only** time and **complete in-memory** time. Kernel-only times are not treated as equivalent across different layouts.
- Complete in-memory time starts from the packed BMP pixel data and ends with the final grayscale buffer, including extraction, conversion and output preparation. Disk I/O is excluded.
- Same inputs, optimized x64 Release build, at least 30 measured runs after warm-up; report mean, median and speedup = `Sequential C time / SIMD time`. Compiler settings and possible auto-vectorization of the C reference are documented.

**iv. Processes that will not be parallelized.** BMP file access, header validation, memory allocation, test orchestration and reporting stay in C. Planar channel extraction may run in sequential C, but its time is always included in the complete planar measurement. Row traversal and remainder handling for the packed path may use scalar C or NASM.

### C. Outputs

1. Grayscale BMPs with correct orientation.
2. Three working implementations: sequential C, planar-float AVX2, direct packed-BMP AVX2.
3. Correctness tables (match status, mismatch count and percentage, maximum difference).
4. Kernel-only and complete in-memory time tables with mean, median and speedup.
5. Performance graphs and an analysis of conversion overhead, memory access, SIMD execution and boundary handling.

## 2. Target Implementation Platform

| Component | Platform |
|---|---|
| Languages | C (reference, BMP I/O, benchmarking); x86-64 NASM (SIMD kernels) |
| Parallelism | CPU SIMD: 256-bit YMM registers, AVX/AVX2 |
| Environment | Microsoft Visual Studio, 64-bit Windows, optimized x64 release build |
| Processor | x86-64 CPU with AVX2 |
| Input / output | 24-bit uncompressed Windows BMP (`BI_RGB`) |
| Data layouts | Planar single-precision channels; direct packed BGR scanlines |
| Version control | GitHub |

The benchmarking environment (processor, compiler configuration, hardware details) is documented for reproducibility.

## 3. Milestones

| Milestone | Plan |
|---|---|
| **Week 6: Proposal** | Revised proposal covering the two SIMD data representations, BMP requirements, numeric conversion policy, benchmarking method and related work. |
| **Week 10: Mid-project update and demo** | Working BMP reader/writer and sequential C conversion, tested with various widths, padding and orientations. Initial planar-float AVX2 implementation and a direct packed-BMP prototype (at least SIMD extraction of BGR values). |
| **Week 13: Final submission and demo** | Both SIMD kernels complete and verified and integrated into the C program; correctness and performance experiments across resolutions; kernel-only and complete in-memory analysis; all source, tests, results and documentation on GitHub. |

## 4. References

1. OpenCV, "Color Conversions." <https://docs.opencv.org/4.13.0/de/d25/imgproc_color_conversions.html>
2. Simd Library, "Simd Image Processing Library." <https://github.com/ermig1979/Simd>
3. Intel Corporation, "Intel 64 and IA-32 Architectures Software Developer's Manuals." <https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html>
4. Microsoft Learn, "BITMAPINFOHEADER structure." <https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader>
