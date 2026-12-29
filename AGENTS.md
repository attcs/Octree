# AGENTS.md — OrthoTree Project Rules

## Repository Constraints

- **External / Vendor Directories**: Do not modify third-party or external directories (`packages`, `external`, `libs`, `vendor`, `vcpkg_installed`). Only scan them when explicitly asked.
- **Encoding Awareness**: Verify file encodings before editing — the repository contains UTF-8, UTF-8 with BOM, and Visual Studio `.sln`/`.vcxproj` files. Preserve existing encodings and line endings.
- **Builds & Benchmarks**: Build, test, and benchmark scripts rely on local toolchains (MSVC/MinGW/vcpkg/TBB) and may fetch external packages; do not run them proactively unless explicitly requested.
- **Never hand-edit/commit `single_include/orthotree.h`**. Always edit modular headers under `include/orthotree/` and let the CI to regenerate.

## Repository Architecture

OrthoTree is a header-only **C++20** N-dimensional spatial tree library (`include/orthotree/`):

- **Entry Headers**:
  - `include/orthotree/octree.h` — Octree / Quadtree / N-D OrthoTree entry point
  - `include/orthotree/bvh.h` — Static BVH entry point
  - `include/orthotree/serialization.h` — Serialization entry point
- **Submodules (`include/orthotree/`)**:
  - `detail/` — Low-level math, Morton/grid spatial indexing (`si_morton.h`, `si_grid.h`, `si_mortongrid.h`), `MemoryResource` / PMR helpers (`memory_resource.h`, `embedded_resource_pmr_map.h`), `inplace_vector.h`, `bitset_arithmetic.h`, `common.h` / `undefs.h`.
  - `core/` — `ot_dynamic_hash_core.h`, `ot_static_linear_core.h`, `bvh_static_linear_core.h`, `ot_query.h`, `ot_managed.h`, `configuration.h`, `entity_adapter.h`, `build_config.h`, `types.h`, `ot_aliases.h`, `bvh_aliases.h`.
  - `adapters/` — `concepts.h`, `general.h`, and third-party adapters (`boost.h`, `cgal.h`, `eigen.h`, `glm.h`, `unreal.h`, `xyz.h`).
  - `serialization/` — `binary_archive.h`, `msgpack_archive.h`, `nvp.h`, `traits.h`, `stl/*.h`, `adapters/*.h`.
- **Single-Header Distribution**:
  - `single_include/orthotree.h` is **auto-generated** by `scripts/amalgamate.py`. **Never edit `single_include/orthotree.h` directly.** Always edit modular headers under `include/orthotree/` and regenerate.
- **Technical Reference**:
  - See `docs/ARCHITECTURE.md` for Core/Query/Managed contracts, Morton bit layout, coordinate rasterization, PMR, and serialization invariants.

## Core Engineering Invariants

- **Language & Style**: C++20, header-only. Follow `.clang-format` for formatting.
- **Exception Safety / `noexcept` Policy**: No internal exceptions are thrown for expected failures (communicated via `std::optional`, `bool`, or result structs); invariant violations use `ORTHOTREE_CRASH_IF` / `assert`. Keep `noexcept` on pure math/indexing helpers, destructors/`Free()`, trivial getters, and genuinely non-allocating moves (static cores). Omit `noexcept` on allocating/copying APIs, `EmbeddedResourcePmrMap` moves, and callback-taking queries/traversals so `std::bad_alloc` and user callback exceptions can propagate (parallel execution policies may still terminate). Serialization headers (`serialization.h`, `serialization/`) throw `std::runtime_error` on invalid data or I/O errors.
- **`Core` vs `Managed`**: `Core` trees store only `EntityID`s and require client geometry synchronization before/during mutations; `Managed` wrappers (`M` suffix) own entity storage and manage lifecycle automatically.
- **`EntityIdStrategy`**: `ContiguousIndex`, `StableIndex`, and `EntityKeyed`.
- **Configuration Macros** (`include/orthotree/core/build_config.h`): `ORTHOTREE__USE_PMR`, `ORTHOTREE__DISABLE_PMR`, `ORTHOTREE__LOCATIONCODE_32`, `ORTHOTREE__LARGE_DATASET`, `ORTHOTREE__PUBLIC_NODE_INTERFACE`, `ORTHOTREE__PUBLIC_LINEARDATA_INTERFACE`, `ORTHOTREE__DEBUG_CHECKS`.
- **Limits**: Supports 1D–63D; max octree depth is 21 (3D 64-bit Morton).

## Project Skills (`.agents/skills/`)

Activate these skills on demand when their workflow applies:
- `run-tests` — Run MSVC, GCC/MinGW, external serialization, adapter, or single-header tests (explicit request only).
- `amalgamate-single-header` — Regenerate and audit `single_include/orthotree.h`.
- `add-geometry-adapter` — Add, update, or audit geometry & serialization adapters.
- `review-orthotree` — Domain-specific C++20 code review and audit checklist.
- `run-benchmarks` — Build and run automatic/manual benchmarks (explicit request only).
