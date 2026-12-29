---
name: run-tests
description: >-
  Run OrthoTree build and test suites (MSVC, GCC/MinGW, external serialization,
  adapters, or single-header). Use ONLY when the user explicitly requests running
  tests, verifying a build, or iterating on compile errors; never run proactively.
---

# Run OrthoTree Tests

> **Hard Gate**: Confirm the user explicitly asked to run tests, verify a build, or iterate on compile errors before running any command. After reporting failures, stop and wait for user approval before applying fixes.

## Prerequisites

- Run commands from the repository root (`g:\!Development\!GitHubPublished\Octree`) unless noted otherwise.
- Do not modify files in `packages/`, `external/`, `libs/`, `vendor/`, or `vcpkg_installed/`.

## Test Suites

### 1. MSVC Unit Tests (Windows Default)

```powershell
powershell -ExecutionPolicy Bypass -File ./tests/unittests/test_msvc.ps1
```

Optional parameters: `-Configuration Debug|Release` and `-Platform x64|x86` (defaults: `Debug`, `x64`).

- Note: Check `.github/workflows/build_and_test.yml` if working across branches. On `master` (v3.2.4), `tests/unittests/unittests.sln` builds `unittests.dll` and `test_msvc.ps1` runs `vstest.console.exe`. On branches migrated to GoogleTest, the build outputs `unittests.exe` instead.

### 2. GCC / MinGW Tests

```powershell
powershell -ExecutionPolicy Bypass -File ./tests/gcc/test_gcc.ps1
```

Configures `./tests/gcc` with MinGW Makefiles into `build_gcc/` and executes the compiled test binary.

### 3. External Serialization Tests (Boost / Cereal / MsgPack via vcpkg)

Run from `tests/serialization_external/`:

```powershell
powershell -ExecutionPolicy Bypass -File ./run_test.ps1
```

- Note: `run_test.ps1` sets `$VCPKG_PATH` to a local path (`G:\!Development\vcpkg`). Verify that path exists on the machine before invoking.

### 4. Adapter Tests

- Solution: `tests/adaptortests/adaptortests.sln` (MSVC + vcpkg manifest in `tests/adaptortests/vcpkg.json`).
- Build and run only when requested, verifying NuGet/vcpkg availability first.

### 5. Single-Header Verification

- Compiled via `tests/unittests/single_header.tests.cpp` as part of the unit test suite.
- If modular headers in `include/orthotree/` were edited, regenerate `single_include/orthotree.h` first (see the `amalgamate-single-header` skill) before validating the single-header test.

## Reporting Results

Report concisely:
1. Compiler, configuration, and platform tested.
2. Overall pass/fail counts (or exact failure status).
3. Exact first compiler/test error(s) with file and line numbers.
4. Stop and wait for user instruction before modifying code to fix failures.
