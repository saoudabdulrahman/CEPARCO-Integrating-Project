# Final Benchmark Environment & Summary (Issue #4)

- **Git Commit Tested:** `920afb1` (`main`, after merging PR #7 and PR #8)
- **Date Collected:** 2026-11-29 (Local time UTC+08:00)
- **Raw Data Files:**
  - Summary CSV: [`results/benchmark_results_final.csv`](benchmark_results_final.csv) (30 rows)
  - Per-iteration samples CSV: [`results/benchmark_results_final_samples.csv`](benchmark_results_final_samples.csv) (900 rows)

---

## Hardware & Software Test Environment

| Component | Details |
|---|---|
| **System Model** | ASUSTeK ASUS Zenbook 14 (`UM3406HA_UM3406HA`) |
| **CPU** | AMD Ryzen 7 8840HS w/ Radeon 780M Graphics (8 cores / 16 logical processors, base 3301 MHz) |
| **Memory (RAM)** | 15.29 GB usable physical RAM |
| **OS** | Microsoft Windows 11 Home Single Language, Version `10.0.26300` (Build `26300`, 64-bit) |
| **Windows Power Plan** | Balanced (`381b4222-f694-41f0-9685-ff5bb260df2e`) |
| **C Compiler** | Microsoft (R) C/C++ Optimizing Compiler Version `19.52.37029` for x64 (VS 2026 v18.12.1) |
| **Assembler** | NASM version `3.02` (compiled Jun 28 2026), `-f win64` |
| **Build Flags** | `cl /nologo /O2 /fp:precise /Qvec-report:2` |
| **Python** | Python `3.15.2` (collector script `tests/collect_benchmarks.py`) |
| **Methodology** | 5 warm-up passes + 30 measured runs per resolution, rotating execution order across all 4 complete-conversion modes (`WARMUPS=5`, `runs=30`); excludes disk I/O and benchmark harness buffer allocation |

---

## Complete In-Memory Conversion Results (`complete_in_memory`)

All timings in milliseconds (ms). Speedups are computed from mean times (`Sequential C / Mode` and `Planar NASM AVX2 / Direct Packed-BMP NASM AVX2`).

| Resolution (Pixels) | Mode | Mean (ms) | Median (ms) | SD (ms) | Min (ms) | Max (ms) | Speedup vs Seq C | Speedup vs Planar AVX2 | Scratch (bytes) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **640 × 480** (307,200) | Sequential C | 6.427 | 6.393 | 0.189 | 5.966 | 6.918 | 1.000× | 0.396× | 0 |
| | Planar C | 7.842 | 7.552 | 0.706 | 7.095 | 9.715 | 0.820× | 0.324× | 3,686,400 (12N) |
| | Planar NASM AVX2 | 2.542 | 2.342 | 0.425 | 2.134 | 3.497 | 2.528× | 1.000× | 3,993,600 (13N) |
| | **Direct Packed-BMP NASM AVX2** | **0.327** | **0.324** | **0.073** | **0.241** | **0.547** | **19.639×** | **7.767×** | **0** |
| **1280 × 720** (921,600) | Sequential C | 19.821 | 19.710 | 0.550 | 18.523 | 20.970 | 1.000× | 0.414× | 0 |
| | Planar C | 22.892 | 22.647 | 0.801 | 21.271 | 24.725 | 0.866× | 0.358× | 11,059,200 (12N) |
| | Planar NASM AVX2 | 8.202 | 8.076 | 1.139 | 5.859 | 11.706 | 2.417× | 1.000× | 11,980,800 (13N) |
| | **Direct Packed-BMP NASM AVX2** | **1.080** | **1.077** | **0.253** | **0.737** | **1.894** | **18.360×** | **7.597×** | **0** |
| **1920 × 1080** (2,073,600) | Sequential C | 44.429 | 44.241 | 0.880 | 43.038 | 45.926 | 1.000× | 0.336× | 0 |
| | Planar C | 49.174 | 49.010 | 0.954 | 47.567 | 52.020 | 0.904× | 0.303× | 24,883,200 (12N) |
| | Planar NASM AVX2 | 14.914 | 14.839 | 0.917 | 13.791 | 18.581 | 2.979× | 1.000× | 26,956,800 (13N) |
| | **Direct Packed-BMP NASM AVX2** | **1.943** | **1.818** | **0.287** | **1.659** | **2.729** | **22.871×** | **7.678×** | **0** |
| **3840 × 2160** (8,294,400) | Sequential C | 176.680 | 176.389 | 2.503 | 172.697 | 182.300 | 1.000× | 0.343× | 0 |
| | Planar C | 194.569 | 194.157 | 3.118 | 190.035 | 203.368 | 0.908× | 0.311× | 99,532,800 (12N) |
| | Planar NASM AVX2 | 60.603 | 59.885 | 4.210 | 55.316 | 76.585 | 2.915× | 1.000× | 107,827,200 (13N) |
| | **Direct Packed-BMP NASM AVX2** | **7.280** | **7.033** | **0.706** | **6.686** | **9.903** | **24.269×** | **8.324×** | **0** |
| **641 × 479** (307,039) | Sequential C | 6.524 | 6.417 | 0.305 | 5.953 | 7.335 | 1.000× | 0.358× | 0 |
| | Planar C | 7.207 | 7.152 | 0.221 | 6.956 | 7.905 | 0.905× | 0.324× | 3,684,468 (12N) |
| | Planar NASM AVX2 | 2.335 | 2.199 | 0.336 | 1.993 | 3.081 | 2.794× | 1.000× | 3,991,507 (13N) |
| | **Direct Packed-BMP NASM AVX2** | **0.276** | **0.264** | **0.047** | **0.248** | **0.463** | **23.667×** | **8.472×** | **0** |

---

## Kernel-Only Secondary Results (`kernel_only_prepared`)

Prepared float channels → grayscale bytes (excludes channel extraction, BGR repacking, and scratch allocation):

| Resolution | Mode | Mean (ms) | Median (ms) | SD (ms) | Min (ms) | Max (ms) | Speedup vs Planar Scalar C |
|---|---|---:|---:|---:|---:|---:|---:|
| **640 × 480** | Planar scalar C | 5.419 | 5.367 | 0.277 | 4.851 | 6.383 | 1.000× |
| | Planar NASM AVX2 + tail | 0.092 | 0.078 | 0.027 | 0.075 | 0.187 | 58.999× |
| **1280 × 720** | Planar scalar C | 16.566 | 16.486 | 0.501 | 15.902 | 17.912 | 1.000× |
| | Planar NASM AVX2 + tail | 0.394 | 0.375 | 0.093 | 0.286 | 0.667 | 42.015× |
| **1920 × 1080** | Planar scalar C | 36.980 | 36.762 | 0.819 | 35.907 | 38.587 | 1.000× |
| | Planar NASM AVX2 + tail | 1.002 | 0.953 | 0.143 | 0.832 | 1.449 | 36.910× |
| **3840 × 2160** | Planar scalar C | 147.544 | 147.564 | 2.904 | 142.574 | 151.939 | 1.000× |
| | Planar NASM AVX2 + tail | 4.223 | 4.185 | 0.208 | 3.976 | 4.975 | 34.940× |
| **641 × 479** | Planar scalar C | 5.668 | 5.523 | 0.319 | 5.327 | 6.729 | 1.000× |
| | Planar NASM AVX2 + tail | 0.088 | 0.079 | 0.023 | 0.077 | 0.179 | 64.083× |

---

## Performance Analysis & Conclusion

- **Direct Packed-BMP NASM AVX2 clearly outperforms Planar-Float AVX2 across all tested resolutions** on complete end-to-end in-memory BMP conversion:
  - **18.36×–24.27× faster than Sequential C** (vs. **2.42×–2.98×** for Planar NASM AVX2).
  - **7.60×–8.47× faster than Planar NASM AVX2** (mean times: `0.327 ms` vs `2.542 ms` at 480p; `1.080 ms` vs `8.202 ms` at 720p; `1.943 ms` vs `14.914 ms` at 1080p; `7.280 ms` vs `60.603 ms` at 4K; `0.276 ms` vs `2.335 ms` at odd-width `641×479`).
- **Why Planar-Float AVX2 loses end-to-end despite a fast kernel (`34.9×–64.1×` kernel-only):**
  - Planar-Float AVX2 must allocate `13N` bytes of temporary image-sized buffers (`3 × float` + `1 × uint8_t` per pixel, reaching **107.8 MB** at 4K), perform scalar channel de-interleaving (`extract_channels`), and repack grayscale bytes back into 24-bit packed BGR output. Those allocation, conversion, and memory-traffic overheads dominate runtime (`~56.4 ms` overhead at 4K out of `60.6 ms` total).
  - **Direct Packed-BMP NASM AVX2** performs byte extraction, float conversion, grayscale math, rounding, and BGR replication directly in SIMD registers (`vpshufb`, `vpmovzxbd`, `vcvtdq2ps`) with **0 bytes** of temporary image-sized scratch memory and sequential cache-friendly row passes.
- **Timing variability:** Direct Packed-BMP AVX2 also exhibits substantially lower standard deviation (`0.047–0.706 ms` vs `0.336–4.210 ms` for Planar NASM AVX2), because avoiding large per-conversion `malloc`/`free` calls eliminates OS page-fault and heap-allocator jitter.
