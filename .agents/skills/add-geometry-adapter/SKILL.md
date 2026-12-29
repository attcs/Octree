---
name: add-geometry-adapter
description: >-
  Add, update, or audit a third-party or custom geometry adapter in
  include/orthotree/adapters/ and its matching serialization adapter. Use when
  integrating a math library (Eigen, GLM, CGAL, Boost, Unreal, etc.) or updating
  adapter concepts and aliases.
---

# Add or Audit Geometry Adapter

## Main Goals (Integration Tiers)

Choose the integration tier that matches the target geometry library:

1. **Fastest / Minimal Integration (`BaseGeometryAdapterConcept` + `GeneralGeometryAdapter`)**:
   - Define only a minimal base adapter satisfying `BaseGeometryAdapterConcept` (type bindings, `DIMENSION_NO`, `BASE_TOLERANCE`, and coordinate/ray/plane accessors) and wrap it with `GeneralGeometryAdapter<MyBaseAdapter>` (see `include/orthotree/adapters/glm.h`).
   - `GeneralGeometryAdapter` automatically provides all default geometric operations (`Add`, `MoveBox`, `Size2`, `Size`, `Dot`, `Distance2`, `Distance`, `MinMaxDistance2`, `MinMaxDistance`, `ArePointsEqual`, `IsNormalizedVector`, `DoesBoxContainPoint`, `GetBoxRelation`, `AreBoxesOverlappedStrict`, `AreBoxesOverlapped`, `GetPointPlaneRelation`).

2. **Highest-Performance / Native Integration (`GeometryAdapterConcept`)**:
   - For math libraries backed by SIMD/BLAS or specialized primitives (e.g., Eigen, Unreal), inherit from `GeneralGeometryAdapter<MyBaseAdapter>` (or implement `GeometryAdapterConcept` directly) and override hot operations (`Size2`, `Size`, `Add`, `Dot`, `Distance2`, `Distance`, `MinMaxDistance`, `ArePointsEqual`, `IsNormalizedVector`, `MoveBox`, `DoesBoxContainPoint`, `AreBoxesOverlapped`, `AreBoxesOverlappedStrict`, `GetPointPlaneRelation`) with the library's native routines (see `include/orthotree/adapters/eigen.h` and `unreal.h`).
   - Any non-overridden methods fall back cleanly to `GeneralGeometryAdapter` defaults.

## How `FloatGeometryAdapterOf<GA>` Interacts with Adapters

`GeneralGeometryAdapter` (`include/orthotree/adapters/general.h`) provides all default geometric operations (`Add`, `Subtract`, `Multiply`, `MovePoint`, `MoveBox`, `Size2`, `Size`, `Dot`, `Distance2`, `Distance`, `MinMaxDistance2`, `MinMaxDistance`, `ArePointsEqual`, `IsNormalizedVector`, `DoesBoxContainPoint`, `DoesBoxContainBox`, `GetBoxRelation`, `AreBoxesOverlappedStrict`, `AreBoxesOverlapped`, `AreBoxesOverlappingStrict`, `AreBoxesOverlappingWithTolerance`, `AreBoxesOverlappingByMinPoint`, `AreBoxesWithinDistance`, `IsPointWithinBoxDistance`, `InflateBoxForRounding`, `GetPointPlaneRelation`, `GetBoxPlaneRelation`, `GetBoxWallDistance`, `GetBoxExtentSum`, `GetBoxVolume`, `GetBoxSurfaceArea`, and `RayHitTester`), while node/grid working geometry uses `FloatGeometryAdapterOf<GA>`:

- **Why `FloatGeometryAdapterOf<GA>` exists**:
  - Resolves to `GA` itself with zero conversion whenever `GA::Scalar` is a floating-point type matching `FloatScalar` and `GA::Vector`/`GA::Box` are default-constructible, copy-constructible/assignable, and trivially copyable; otherwise falls back to `GeneralGeometryAdapterND<DIMENSION_NO, FloatScalar>` (or an explicit `GA::FloatGeometryAdapter` override).
  - Guarantees internal node/grid math (`OrthoTreeCoreBase`, `GridSpaceIndexing`, `MortonGridSpaceIndexing`, node MBRs, BVH SAH surface area, `RayHitTester`) always uses valid floating-point working types — so non-default-constructible (`RigidPoint`/`RigidBox`), non-trivially-copyable (`CGAL`), or integral-scalar user geometry types stay supported cleanly without integer truncation or overflow.
- **Adapter bridge & performance split**:
  - Cross-adapter helpers (`detail::ConvertPoint`, `detail::ConvertBox`, `detail::ConvertEntityToBox`, `detail::UniteInBox`) pass references through with zero copy when `FloatGA == GA`, and otherwise read `GA::GetPointC`, `GA::GetBoxMinC`, and `GA::GetBoxMaxC` inside tight loops—so coordinate accessors **must be `constexpr`, `noexcept`, and trivially inlinable**.
  - Core/Query also call `GA::IsNormalizedVector(...)` (in plane/frustum/ray checks) and `MakePoint()`/`MakeBox()` (zero-initialized coordinates/bounds; e.g., Eigen/Unigine must not leave uninitialized or inverted bounds in `MakePoint()`/`MakeBox()`). Core serialization (`serialization.h`) normalizes internal geometry to canonical `std::array<FloatScalar, DIM>` / `BoundingBoxND<DIM, FloatScalar>` when needed, keeping serialized formats adapter-independent without requiring an external serialization adapter.
  - **Where native overrides pay off**: With zero-conversion float adapters, node-level geometry (`MakeBox`, `UniteBoxes`, `Add`, `Subtract`, `DoesBoxContainBox`, `GetBoxCenter`, `GetBoxSize`) also dispatches through `GA`, alongside entity-level predicates and distance queries (`DoesBoxContainPoint`, `AreBoxesOverlapped`, `AreBoxesOverlappedStrict`, `GetPointPlaneRelation`, `Distance`, `MinMaxDistance`, `ArePointsEqual`, `MoveBox`).

## Reference Files

- Concept definitions: `include/orthotree/adapters/concepts.h`
- Default generic implementation & cross-adapter helpers: `include/orthotree/adapters/general.h`
- Existing adapters: `glm.h` (minimal `GeneralGeometryAdapter` wrapper), `eigen.h` & `unreal.h` (custom native overrides), `boost.h`, `cgal.h`, `xyz.h`

## Checklist

1. **Header & Custom Include Override**:
   - Include `../octree.h` (and `../bvh.h` if providing BVH aliases).
   - Wrap the third-party include behind an override macro so users with vendored paths can override it:
     ```cpp
     #ifndef ORTHOTREE_<LIB>_INCLUDE
     #define ORTHOTREE_<LIB>_INCLUDE <vendor/header.hpp>
     #endif
     #include ORTHOTREE_<LIB>_INCLUDE
     ```

2. **Implement `BaseGeometryAdapterConcept` (`include/orthotree/adapters/concepts.h`)**:
   - Nested types: `Scalar`, `FloatScalar` (`std::is_floating_point_v`), `Vector`, `Box`, `Ray`, `Plane`.
   - Static constexpr constants: `DIMENSION_NO` (`dim_t`), `BASE_TOLERANCE` (`FloatScalar`).
   - Point accessors: `GetPointC(cp, d)`, `SetPointC(p, d, v)`.
   - Box accessors: `GetBoxMinC(cb, d)`, `GetBoxMaxC(cb, d)`, `SetBoxMinC(b, d, v)`, `SetBoxMaxC(b, d, v)`.
   - Ray accessors: `GetRayOrigin(r)`, `GetRayDirection(r)`.
   - Plane accessors: `GetPlaneNormal(p)`, `GetPlaneOrigoDistance(p)`.
   - Provide `MakePoint()` / `MakeBox()` returning zero-initialized geometry when types are default-constructible (required by `GeneralGeometryAdapter`, `GridSpaceIndexing`, and core node/box storage).

3. **Satisfy `GeometryAdapterConcept`**:
   - Wrap the base adapter with `GeneralGeometryAdapter<Base>` (fastest integration), and override native/SIMD operations where profitable (highest performance).
   - Validate both concepts with `static_assert(BaseGeometryAdapterConcept<...>)` and `static_assert(GeometryAdapterConcept<...>)`.

4. **Verify Geometric Conventions & `noexcept`**:
   - Plane equation sign convention: `origo_distance = dot(normal, any_point_on_plane)` (e.g., Eigen negates `plane.offset()`).
   - Ensure `FloatScalar` is floating-point when `Scalar` is integral (e.g., `std::conditional_t<std::is_floating_point_v<Scalar>, Scalar, float>`).
   - Mark pure coordinate/math adapter functions `noexcept` (and `constexpr` where possible) for tight-loop efficiency and inlining.

5. **Type Aliases**:
   - Expose Point & Box, Core & Managed (`M` suffix), Static & Dynamic, Map variants, and BVH aliases consistent with `core/ot_aliases.h` and `core/bvh_aliases.h`.

6. **Serialization Adapter**:
   - Add `include/orthotree/serialization/adapters/<lib>.h` if the external types are serializable via OrthoTree archives (`binary_archive.h`, `msgpack_archive.h`, Boost/Cereal NVP).

7. **Amalgamation Registration (`scripts/amalgamate.py`)**:
   - Add the new adapter header (and serialization adapter header) to `entries`.
   - Add a guard rule in `get_guard_info()` checking `#if defined(ORTHOTREE_<LIB>_SUPPORT)` (and auto-detection macro if safe).

8. **Tests & Documentation**:
   - Add compile-time `static_assert` concept checks and runtime tests in `tests/unittests/adapter.tests.cpp` and/or `tests/adaptortests/test.cpp`.
   - Update `README.md` (Supported adapters list & Single-Header macro list) and `docs/README.md`.
   - Do **not** build or run tests automatically unless explicitly asked.
