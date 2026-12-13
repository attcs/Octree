---
name: run-benchmarks
description: >-
  Build, run, and compare OrthoTree benchmarks under benchmarks/automatic/ or
  benchmarks/manual/. Use ONLY when the user explicitly requests running benchmarks
  or measuring performance.
---

# Run OrthoTree Benchmarks

> **Hard Gate**: Never build or run benchmarks proactively. Only proceed when the user explicitly asks to run benchmarks or measure performance.

## 1. Automatic Benchmarks (Google Benchmark)

Located in `benchmarks/automatic/` (uses `benchmarks/automatic/external/benchmark`, C++20, optional TBB).

- Can be configured standalone or from the root CMake project:
  ```powershell
  cmake -S . -B build_bench -DORTHOTREE_BUILD_BENCHMARKS=ON
  cmake --build build_bench --config Release
  ```
- **Always build in `Release` mode** (`ENABLE_OPTIMIZATIONS` defaults to `ON`, enabling `/O2 /arch:AVX2` on MSVC or `-O3 -march=native -mavx2` on GCC/Clang). Never report Debug timings as performance results.

## 2. Manual Benchmarks

- **Windows (MSVC)**: `benchmarks/manual/benchmarks.sln` (`Release | x64`).
- **GCC / Linux**: `benchmarks/manual/CMakeLists.txt` (requires TBB; uses `-O3 -march=native -mavx2 -ffast-math`).

## 3. Baseline Comparison & Hygiene

- Reference baselines live in `docs/benchmarks.txt` and `docs/ethalon*.txt`.
- Save temporary benchmark outputs inside the build directory or artifact scratch directory.
- Do **not** overwrite tracked `docs/ethalon*.txt` or `docs/benchmarks.txt` unless the user explicitly asks to update baselines.
- Report hardware/OS context, compiler & flags, build configuration (`Release`), and side-by-side deltas against baseline.
