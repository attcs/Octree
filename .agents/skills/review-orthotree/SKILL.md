---
name: review-orthotree
description: >-
  Perform an in-depth code review or audit of OrthoTree C++20 headers, tests,
  serialization, and amalgamation. Use when reviewing PRs, auditing subsystems,
  or checking for UB, numerical edge cases, and API regressions.
---

# Review OrthoTree Codebase

Apply these domain-specific checks when auditing PRs, headers, or subsystems under `include/orthotree/`, `tests/`, `scripts/`, and `docs/`.

## Subsystem Checklists

### 1. Memory, PMR & Low-Level Containers (`detail/`)
- `detail/memory_resource.h`, `detail/embedded_resource_pmr_map.h`:
  - Verify alignment handling, copy/move ownership, reallocation, and free-list deallocation (no leaks or dangling memory resource pointers after move).
  - Check parity between PMR-enabled (`ORTHOTREE__USE_PMR` / default MSVC) and PMR-disabled (`ORTHOTREE__DISABLE_PMR`) builds, plus `ORTHOTREE__LARGE_DATASET`.
- `detail/inplace_vector.h`, `detail/bitset_arithmetic.h`, `detail/zip_view.h`, `detail/sequence_view.h`:
  - Verify explicit object lifetimes (`std::construct_at`, `std::destroy_at`, `std::launder`), bounds checks, and non-trivial / move-only element handling.

### 2. Morton Coding & Spatial Grid (`detail/si_morton.h`, `si_grid.h`, `si_mortongrid.h`)
- Verify BMI2 / AVX2 (`_pdep_u64`, `_pext_u64`) paths vs portable fallback on both 32-bit and 64-bit targets.
- Check for shift undefined behavior (`>= bitwidth` or negative shifts), `ORTHOTREE__LOCATIONCODE_32`, depth limits (max depth 21 in 3D), and dimensions up to 63D.
- Check boundary clamping when coordinates equal `Box.Max` or drift slightly outside due to floating-point rounding.

### 3. Core Tree Structures (`core/`)
- `core/ot_dynamic_hash_core.h`, `core/ot_static_linear_core.h`, `core/bvh_static_linear_core.h`:
  - Edge cases: empty tree, 1 element, identical/coincident coordinates, degenerate/zero-volume or flat-axis AABBs, NaN/Inf inputs.
  - `ALLOW_OUT_OF_SPACE_INSERTION` (`true` vs `false`): root resizing vs failed insertion/partial creation invariants.
  - `LOOSE_FACTOR` math, `NodeGeometryStorage` (`None`, `MinPoint`, `MBR`), `USE_REVERSE_MAPPING`.
  - `EntityIdStrategy`: `ContiguousIndex` index renumbering on `Erase`, `StableIndex` holes, `EntityKeyed` lookups.
  - Static BVH / OrthoTree: binned SAH degenerate cases, `PAR_EXEC` (`std::execution`) thread safety and determinism.

### 4. Query Engine & Managed Wrapper (`core/ot_query.h`, `core/ot_managed.h`)
- Queries: `RangeSearch`, `PickSearch`, `GetNearestNeighbors` (`k=0`, `k>N`, ties, loose-tree lower-bound pruning), `RayIntersectedFirst` / `RayIntersectedAll` (axis-aligned rays, origin inside AABB, `toleranceIncrement`, `-ffast-math`), `PlaneSearch` / `PlaneIntersection` / `PlanePositiveSegmentation`, `FrustumCulling`, `CollisionDetection` (self vs cross-tree symmetry/duplicates), `Query()`, `Traverse*` (`TraverseControl` pruning).
- `noexcept` policy: keep `noexcept` on pure math/indexing helpers, destructors/`Free()`, trivial getters, and genuinely non-allocating moves (static cores); avoid forcing `noexcept` on allocating/copying APIs, `EmbeddedResourcePmrMap` moves, `.at()` calls, or arbitrary user callbacks.
- `Managed` (`ot_managed.h`): CTAD guides, move-only & non-default-constructible entities, `Core` synchronization invariants.

### 5. Adapters & Serialization (`adapters/`, `serialization/`)
- Adapters: concept conformance (`concepts.h`), plane/ray sign conventions, `TFloatScalar` defaults, alias completeness.
- Serialization (`serialization.h`, `binary_archive.h`, `msgpack_archive.h`, `stl/*.h`, `adapters/*.h`):
  - Bounds validation before allocating container sizes from untrusted/corrupted input streams (OOM / buffer over-read).
  - Endianness, `size_t`/`index_t` width portability, round-trip fidelity across Dynamic/Static/BVH/Managed/PMR configurations.

### 6. Macro Hygiene, Packaging & Docs
- `detail/common.h` / `detail/undefs.h`: check for unprefixed macro leakage (e.g. `CRASH`, `EXEC_POL_*`).
- `scripts/amalgamate.py` & `single_include/orthotree.h`: check `STD_HEADERS` hoisting, `#if` guard placement, and single-header sync.
- `CMakeLists.txt`, CI workflows, `README.md`, `docs/README.md`: check version alignment, doc links, and stale scripts.

## Output Format

Group findings by severity with clickable `file://` links (including line numbers) and minimal reproducer cases where applicable:
- **P0 — Bugs / UB / Data Corruption / Security**
- **P1 — Correctness Edge Cases & Portability Issues**
- **P2 — API Design, Performance & Maintainability**
- **P3 — Docs, CI, Scripts & Repo Hygiene**
