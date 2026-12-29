# Changelog

## 2026-12 v3.5.0

New features
* Added batch `Update()` to `DynamicHashOrthoTreeCore` (`core/ot_dynamic_hash_core.h`) supporting sparse `[EntityID, Geometry]` pairs/tuples, `EntityKeyed` entity ranges, contiguous `Geometry`/`Entity` ranges, and `EntityID`-range updates over already-mutated containers, with optional `PAR_EXEC` parallelism and an `UpdateResult` return struct (`failedEntities`, `IsSuccess()`, `explicit operator bool()`).
* Exposed batch `Update()` in `OrthoTreeManaged` (`core/ot_managed.h`) for both `EntityKeyed` and indexed (`ContiguousIndex` / `StableIndex`) containers, synchronizing `m_entities` only for succeeded updates while preserving previous state on failed/missing entries.
* Added depth-bucketed bottom-up `NodeGeometryStorage::MBR` tightening and out-of-space root-box expansion/tightening (`None` / `MinPoint`) during batch `Update()`.

API & error-handling improvements
* Narrowed `noexcept` to pure math/indexing helpers, destructors/`Free()`, trivial getters, and genuinely non-allocating moves (static cores). Removed `noexcept` from allocating/copying APIs, `MemoryResource` allocating/free-list-mutating operations, `EmbeddedResourcePmrMap` move ctor/assign (which re-insert into the destination pool resource), `DynamicHashOrthoTreeCore` copy and forced-`noexcept` defaulted move (now deduced from `m_nodes`), `detail::at` `.at()` fallbacks, and callback-taking query/traversal/`OrthoTreeManaged` methods so `std::bad_alloc` and user callback exceptions can propagate (parallel execution policies may still terminate).
* Replaced `m_nodes.at(...)` inside `noexcept` `DynamicHashOrthoTreeCore::GetBox`, `GetNode`, and `LinkOrphanNodes` with `find()` + `ORTHOTREE_CRASH_IF` to avoid throwing `std::out_of_range` into `noexcept`.
* Updated error-handling documentation in `docs/README.md`, `docs/ARCHITECTURE.md`, and `AGENTS.md` (including `-fno-exceptions` / `/EHs-c-` guidance and accurate `BinaryArchive` exception behavior).

Performance improvements
* Added same-node stationary fast path (zero `MemoryResource` churn for entities staying in their leaf), single-pass flat-sorted per-node compaction with bottom-up empty-node pruning, existing-tree-aware bulk radix/cluster re-insertion, and single-pass `O(N)` fallback when `USE_REVERSE_MAPPING == false`.
* Faster bulk `Insert()` via shared `InsertEntityLocations` pipeline and direct contiguous geometry indexing for MBR updates.

## 2026-12 v3.4.0
Bugfixes
* Fixed grid rasterization and loose-tree world-space cell center calculation for non-zero domain origins (`GridSpaceIndexing`) and out-of-space point lookup (`MortonGridSpaceIndexing`).
* Fixed 64-bit `CompactLocationData` depth shift truncation and depth-ignoring sorting comparator (`si_morton.h`).
* Fixed `MemoryResource` segment shrinking, compaction, bucket reset in `Reset()`, and `EmbeddedResourcePmrMap` move/destruction lifecycle.
* Fixed `inplace_vector::insert` shifting order, high-dimensional bitset radix partitioning word indexing (`partitioning.h`), and mutable/fixed-extent `std::span` support in `detail::getID`.
* Fixed `StaticBVHLinearCore` and `StaticLinearOrthoTreeCore` node storage promotion above 256 nodes, safe accessors on default-constructed/empty trees, `Create()` re-initialization cleanup, and SAH split axis selection on coincident or extreme coordinates.
* Fixed `DynamicHashOrthoTreeCore` out-of-space rejection rollback in `Create()`, atomic `Update()`, bulk `Insert()` `failedEntities` reporting with custom hashes, ancestor-node lookup in `Contains(geometry)`, MBR bounds maintenance on leaf insertion and `Move()`, `Clear()` state reset, and `UpdateIndexes()` cycle handling.
* Fixed `EntityAdapterDefault::Exchange` lvalue handling, `StableIndex` reverse-map `Erase`/`Contains`, and minor adapter concept/Eigen/General helper issues.
* Added empty-tree (`GetNodeCount() == 0`) guards across traversal, `PickSearch`, `RangeSearch`, `FrustumCulling`, `Query`, `GetNearestNeighbors`, `RayIntersectedAll`, `RayIntersectedFirst`, and `IsEqualTo`.
* Fixed `RangeSearch` tiny-volume box underflow rejection, `InsertUnique` (`noexcept`, keyed `InsertionMode` support, tolerance check), `BySatisfies` generic lambda support, `GetNearestNeighbors` negative/`NaN` bounds and zero-distance ties, and `RayIntersectedAll`/`RayIntersectedFirst` zero/negative/`NaN` distance bounds, node pruning, and `float`-tree `double::max()` clamping.
* Fixed `IsEqualTo` structural subtree comparison for >3D trees, `MBR` storage, and `StaticBVHLinearCore`.
* Fixed `OrthoTreeManaged`: prevented dangling reference in `Get()`, synchronized entity storage on partial out-of-space construction, added duplicate/missing key guards and rollback on failure across `Add`/`AddUnique`/bulk `Add`/`Update`, preserved move-only arguments, constrained `Clear`/`Reset` for static cores, and fixed `Move()` across adapters and high dimensions.
* Fixed `IS_CONTIGUOUS_CONTAINER` typos in aliases, removed duplicate `OctreeBoxMap`/`StaticOctreeBoxMap` declarations, added `QuadtreeBoxUDMap`/`StaticQuadtreeBoxUDMap` (retaining `Quadree*` compatibility aliases), and added missing 1D `Dualtree*Map` and 4D `Hexatree*M`/`StaticHexatree*M` aliases.
* Fixed `CGAL::QuadtreeBoxMap` alias, `Unreal` integral `FloatScalar` promotion and `BoxMap` defaults, `glm::quadtree_point_c`/`quadtree_point_map_c` `_f` defaults, `serialization.h` PMR activation consistency, and `amalgamate.py` Boost/CGAL/`<execution>`/`<memory_resource>` guards.
* Fixed `GeneralGeometryAdapter` tolerance and `NaN` edge cases: `RayHitTester::BoxHitTest` lateral tolerance on slightly tilted rays and zero-thickness flat AABBs, `AreBoxesOverlapped` containment tolerance, negative-tolerance `RangeSearch(..., Overlap)` node pruning consistency, and fail-closed `NaN` comparisons.
* Fixed serialization for 15D+ trees (`std::bitset`), dynamic `Eigen::Matrix`, `CGAL::Ray_2`/`Ray_3` (`CGAL::Vector_2`/`Vector_3`), `Eigen::ParametrizedLine`/`Hyperplane`, `MsgPackArchive` `const` support, `BinaryInputArchive`/`BinaryOutputArchive` `std::istream`/`std::ostream` support, and ADL for third-party serialization adapters.
* Hardened deserialization against corrupted streams and data corruption: `MemoryResource` reset on reload into non-empty trees, stream error checks, `bool` normalization, `inplace_vector`/`std::array`/`std::variant` bounds checks, version validation, portable `uint64_t` counts, and post-load bounds checks on static cores.

Performance improvements
* Faster collision detection
* Added all-`Positive` subtree fast-path in `FrustumCulling` to skip per-entity plane tests when an entire node lies inside all frustum planes.
* Preconverted `Query` compound conditions once before DFS traversal and pre-reserved buffers for sized condition ranges and full-tree `RangeSearch` hits.
* Enabled `OrthoTreeManaged::Erase` to route through `CONFIG::USE_REVERSE_MAPPING` when available.

Miscellaneous
* InternalGeometryModule (IGM) is removed.
* Microsoft Test framework is replaced with GTEST.
* CRTP-based geometric adapter for optional function overriding.
* Expanded regression unit test coverage across `detail/`, core trees (`StaticBVH`, static/dynamic `OrthoTree`), queries, `OrthoTreeManaged`, and move-only adapters.

## 2026-12 v3.3.0

New feature
* UNIGINE Engine adapter. See [adapters/unigine.h](./include/orthotree/adapters/unigine.h)
* CMake build of unit tests, adapter tests and benchmarks (`ORTHOTREE_BUILD_TESTS`, `ORTHOTREE_BUILD_BENCHMARKS`)

## 2026-05 v3.2.4

Miscellaneous
* Amalgamated, easy-to-use single include header alternative. See [single_include/orthotree.h](./single_include/orthotree.h)

## 2026-04 v3.2.3

Bugfixes
* Fix Morton code generation for 64-bit coordinates in 3D with AVX2 and BMI2 (in the case of deep trees).

## 2026-04 v3.2.2

Bugfixes
* Fix bulk-Insert logic

## 2026-04 v3.2.1

Performance improvements
* Better `MemoryResource`

## 2026-03 v3.2.0

New feature
* Serialization support

## 2026-03 v3.1.1

Bugfixes
* Memory resource could cause memory leak.
* Typos in adapter headers.

Miscellaneous
* Managed types now have a new constructor that takes only the bounding box and the depth.

## 2026-03 v3.1.0

New features
* Static BVH linear core is added.

## 2026-03 v3.0.0
Major refactorization with large interface change.

> [!CAUTION]
> `RayIntersectedAll()` has a new, `toleranceIncrement` parameter, which can be misinterpreted as `maxExaminationDistance`, causing **false positive hits**.

Interface changes
* Geometric types and `DIMENSION_NO` moved into the `BaseGeometryAdapter` (formerly `AdaptorGeneralBasics`)
* `BASE_TOLERANCE` is added to the `BaseGeometryAdapter`, and it is applied as default parameter.
* `TFloatScalar` is introduced: integer based geometry calculation is very hectic. Internal calculation uses this type and tolerances.
* EntityAdapter is introduced: this allows any type of system adoption. For more details see the [EntityAdapter](./include/orthotree/core/entity_adapter.h).
* Configuration is introduced. For more details see the [configuration.h](./include/orthotree/core/configuration.h).
* `Container` types are renamed to `Managed`, and `C` postfix is changed to `M`
* Split strategy is removed completely: Last iteration (single depth split) was an inferior solution in every aspect to the regular octree. Loose tree is introduced instead.
* `Visit*()` functions are changed: `TraverseNodesBreadthFirst()`/`TraverseNodesDepthFirst()`/`TraverseNodesByPriority()`. 
  Only one lambda is required which 
  * input is `NodeValue` (currently std::pair<const NodeID, Node>, but do not rely on in long term), other API function are available to ask node geometry data and entities (`GetNodeMinPoint()`, `GetNodeSize()`, `GetNodeEntities()`).
  * must return `TraverseControl` enum to control the traverse.
* Out of modelspace entities handling now is configurable. Default behavior is changed to allow.
  * Allow = true [Default]: OoM entities will be placed in the Root. Root bounding box will be changed to enclose the new entity.
  * Allow = false: OoM entity related operations will be failed, and no changes will be applied to the tree. (E.g. Insert/Update) Creation will be partial.
* `Insert()` is changed: it will split the overflowed node. 
  * `InsertWithRebalance()` is removed in favor of `Insert()`.
  * `InsertIntoLeaf()` inherited the original behavior. An  `InsertionMode` enum controls whether to be restricted to the existing nodes or create new ones.
  * Efficient bulk insert overload is added.
* `Query()` function is added for complex combined queries: simultaneous frustum culling, plane intersection, range search and custom tester.
* Custom template `EntityTester`-s were added to queries. (Both entityID/Entity and geometry-related testers are allowed.)
* `RangeSearch()` function is changed: `isFullyContain` template parameter is removed and `RangeSearchMode` enum is added as function parameter.
* `bool`-flagged parallelism parameters are replaced with `ExecutionTags`.
* Required adapter includes are added to the public headers. For custom include path, a build macro is available. (E.g. Eigen: `#define ORTHOTREE_EIGEN_INCLUDE <my_vendor/Eigen/Geometry>`)

New features
* Static octree is implemented. Immutable orthotree with contiguous memory layout.
* Bulk `Insert()` for dynamic octree.
* Loose octree option.
* MBR node storage option.

Miscellaneous
* Code is restructured from single to multi header structure.
* Double precision is used in grid calculation for float32 based geometry with larger depth to avoid numerical issues.
* `RayIntersection` functions was not prepared for fast-math compiler options, it is fixed.
 
Performance improvements
* Loose octree has major performance advantage for picking.

## 2025-11 v2.7
Interface changes
* `GetNearestNeighbors()` supports boxes, and changed to be more numerically robust.
* `RayIntersected*()` functions changed to be more numerically robust.

## 2025-05 v2.6
Interface changes
* Exposing of Node's entities responsibility was moved to the Tree class
* General split depth increasement strategy is removed. The one-level deeper solution is applied: `DO_SPLIT_PARENT_ENTITIES`
* Default EntityID type is changed to `uint32_t`
* `Node::GetChildren()` is a range now instead of `std::vector` 
* Naming issues around node's max element and max depth ID are solved
* Distance sorted result requirement is added to `GetNearestNeighbors()`

Performance improvements
* Box creation
* Both the internal and between-tree version of `CollisionDetection()`
* `RayIntersectedFirst()`
* `GetNearestNeighbors()`

Miscellaneous
* Automatic Benchmark is added
* Children key storage is changed to bitflag for smaller dimensions.
* W4 warning level

Bugfixes
* Minor bugfixes in `InsertWithRebalance()`
* Minor bugfix in `GetNearestNeighbors()`

New benchmarks
* Creation for 6D points
* `GetNearestNeighbors()` for 6D and 63D

## 2025-01-19 v2.5
Interface changes
* `std::execution` is dropped from the interface. `bool IS_PARALLEL_EXEC` is used instead.
* `Id` is replaced to `Entity`: `CollectAllEntitiesInDFS`/`BFS` `EraseEntity`

New features
* `InsertUnique()` for unique insertion of points
* `RangeSearchNodes()` for range search of nodes
* `BMI2` instruction set to enhance `Morton` `Encode()`/`Decode()` (Use `AVX2`)

Maintenance
* Increased performance of `GetNearestNeighbor()`
* `AddAndRebalance` and `AddUnique` is added to the `Container`

## 2025-01-14 v2.4
Refactorizations
* Morton Z-order space indexing separation
* Grid space indexing separation

Bugfixes
* Container type move constructor fix

## 2024-12-26 v2.3
New features
* Support of abstract classes

Refactorizations
* Internal geometry module

## 2024-12-22 v2.2
New features
* Allowing associative container type for the entity-geometries

Maintenance
* Support compilers w/o `std::execution` (e.g. Apple Clang)

## 2024-07-28 v2.1
New features
* Rebalancing insert
* Removing empty nodes during `Erase`

## 2024-03-24 v2.0
New features
* New adaptors: glm, boost, CGAL
* Built-in `Ray` and `Plane` types

Refactorizations
* New, more capable adaptor concept
* Separated Adapter tests
* Support of `Eigen::Hyperplane` and `Eigen::ParametrizedLine`
* Support of Unreal Engine `FRay`, `FPlane`

Maintenance
* GCC compile action
* Fix a bug in `Insert()` 

## 2024-03-02
New features
* New adaptors: Eigen, Unreal Engine, XYZ
* Plane related search and intersection check
* Frustum culling
* User-defined function for Collision detection
* Depth-first search visitor

Refactorizations
* Clang format and naming changes
* entity_id_type and max_element_type are replaced with size_t
* ID generation is removed

## 2024-01-16
* Tolerance is added to the Ray intersection functions
* Bugfixes

## 2023-01-11
* Split strategy performance upgrade
* GCC support
* Bugfixes

## 2022-01-30 v1.0
New features
* Container type
* Split strategy for boundingbox-type tree
* Collision detection inside the tree
* Ray intersections
* k-Nearest Neighbors

Maintenance
* Benchmarks
* Bugfixes

## 2021-04-26
* First commits