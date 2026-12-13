---
name: amalgamate-single-header
description: >-
  Regenerate and verify the amalgamated single-header file single_include/orthotree.h
  from modular headers in include/orthotree/ using scripts/amalgamate.py. Use when
  modular headers or adapters change and the single header needs updating or auditing.
---

# Amalgamate Single Header

> **Rule**: Never hand-edit `single_include/orthotree.h`. Always edit modular headers under `include/orthotree/` and regenerate.

## Steps

1. **Check `scripts/amalgamate.py` registration** (if headers/adapters were added or renamed):
   - Verify all public entry headers are listed in `entries` in `scripts/amalgamate.py`.
   - Verify any guarded third-party adapter or archive header is mapped in `get_guard_info()` (e.g., `ORTHOTREE_EIGEN_SUPPORT`, `ORTHOTREE_GLM_SUPPORT`, `ORTHOTREE_BOOST_SUPPORT`, `ORTHOTREE_CGAL_SUPPORT`, `ORTHOTREE_UNREAL_SUPPORT`, `ORTHOTREE_SERIALIZATION_MSGPACK_SUPPORT`).
   - Verify any newly used C++ standard library header is present in `STD_HEADERS` so it is hoisted and deduplicated cleanly.

2. **Audit macro & include hygiene**:
   - `amalgamate.py` inlines each local header at most once (`processed` set) and hoists recognized `STD_HEADERS` to the top of `single_include/orthotree.h` unconditionally (ignoring surrounding `#if` guards).
   - Check `include/orthotree/detail/common.h` and `include/orthotree/detail/undefs.h` to ensure internal helper macros do not leak or break when headers are concatenated in entry order.

3. **Regenerate `single_include/orthotree.h`** from the repository root:

   ```powershell
   python scripts/amalgamate.py
   ```

   *(Alternatively, if CMake is already configured with Python3: `cmake --build <build_dir> --target generate_single_header`.)*
   Note that `amalgamate.py` runs `clang-format -i` on `single_include/orthotree.h` if `clang-format` is on `PATH`.

4. **Verify the generated output**:
   - Inspect `git diff --stat single_include/orthotree.h`.
   - Confirm third-party adapter sections remain wrapped in `// --- Start of Guarded Adapter: ... ---` / `#if defined(...)` / `#endif` blocks.
   - Check that no duplicate license blocks or stray `#pragma once` lines remain mid-file.

5. **Optional compile verification**:
   - Do **not** compile proactively. Only if the user explicitly requested build/test verification, use the `run-tests` skill (which exercises `tests/unittests/single_header.tests.cpp`).
