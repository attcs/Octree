# OrthoTree Architecture

Technical reference for OrthoTree's internal layering, spatial indexing invariants, core/query/managed contracts, memory layout, and compile-time configuration.

## 1. Layered Module Architecture

High-level dependency direction (arrows point upward from dependent to dependency; transitive edges omitted for clarity):

![Layered Module Architecture](./module_architecture.svg)

`single_include/orthotree.h` is auto-generated from the modular headers by `scripts/amalgamate.py` and must never be edited directly.

---

## 2. Class Hierarchy & Layer Contracts

![Class Hierarchy & Layer Contracts](./class_hierarchy.svg)

- **Core inheritance vs. standalone**: `DynamicHashOrthoTreeCore` and `StaticLinearOrthoTreeCore` publicly inherit `OrthoTreeCoreBase`. `StaticBVHLinearCore` does **not** inherit `OrthoTreeCoreBase`; it implements the `OrthoTreeCoreView` interface directly.
- **`OrthoTreeCoreView` concept** (`include/orthotree/core/ot_query.h`): defines the required interface for any spatial tree core (`NodeID`, `NodeIDCR`, `NodeValue`, `EA`, `GA`, `CONFIG`, `FloatGA`, `GetRootNodeID()`, `GetRootNodeValue()`, `GetNodeValue(nodeID)`, `GetNodeChildren(nodeValue)`, `GetNodeEntities(nodeValue)`, `GetNodeBox(nodeValue)`, `GetNodeMinPoint(nodeValue)`, `GetNodeSize(nodeValue)`, `AreChildNodesOverlapping()`, `IsNodeEntitiesEmpty(nodeValue)`, `GetNodeCount()`).
- **`OrthoTreeQueryBase<TOrthoTreeCore>`** (`include/orthotree/core/ot_query.h`): uses **compile-time mixin inheritance** (`class OrthoTreeQueryBase : public TOrthoTreeCore`) to produce the three public Core aliases (`DynamicOrthoTreeBase`, `StaticOrthoTreeBase`, `StaticBVHLinearBase`) and provides spatial queries uniformly across all cores:
  - `RangeSearch`, `PickSearch`, `GetNearestNeighbors` (kNN for points and boxes)
  - `RayIntersectedFirst`, `RayIntersectedAll`
  - `PlaneSearch`, `PlaneIntersection`, `PlanePositiveSegmentation`, `FrustumCulling`
  - `CollisionDetection` (internal self-collision and cross-tree)
  - Combined `Query()`, and `TraverseNodes*` / `TraverseEntities*` returning `TraverseControl` (`Continue`, `SkipChildren`, `Terminate`)
- **`OrthoTreeManaged<TQueryTree>`** (`include/orthotree/core/ot_managed.h`): uses **composition** (not inheritance), owning `m_tree` (`TQueryTree`) and `m_entities` (`EA::EntityContainer`). Mutations (`Add`, `Update`, `Erase`) update storage and tree together. By contrast, `Core` types store only `EntityID`s and require client geometry synchronization before/during mutations.

---

## 3. Tree Core Implementations

| Core | Header | Mutability & Layout | Key Traits |
| :--- | :--- | :--- | :--- |
| **`DynamicHashOrthoTreeCore`** | `core/ot_dynamic_hash_core.h` | Mutable hash/map tree | Inherits `OrthoTreeCoreBase`. Uses `UMapNodeContainer` with `SentinelMortonHash` for linear trees (`DIM < 15`) and `MapNodeContainer` for `15 <= DIM <= 63`. Optional reverse map (`USE_REVERSE_MAPPING`: `ReverseMapIndexed` vector or `ReverseMapKeyed` hash map). Supports `Insert` (single/bulk), `InsertIntoLeaf` (`InsertionMode::Balanced\|LowestLeaf\|ExistingLeaf`), `InsertUnique`, `Update` (single/batch), `Erase`, `UpdateIndexes`. |
| **`StaticLinearOrthoTreeCore`** | `core/ot_static_linear_core.h` | Immutable SoA linear tree | Inherits `OrthoTreeCoreBase`. Constrained to `GA::DIMENSION_NO <= 16 && SI::IS_LINEAR_TREE`. Stores `NodeID = uint32_t`, `m_nodeDepthIDs`, contiguous `m_entityStorage`, and adaptive segment widths via `std::variant<NodeStorage256, NodeStorage65536, NodeStorageGeneral>` (`uint8_t`/`uint16_t`/`uint32_t`, with `uint64_t` entity segments when `ORTHOTREE__LARGE_DATASET` is defined). |
| **`StaticBVHLinearCore`** | `core/bvh_static_linear_core.h` | Immutable N-ary SAH BVH | Standalone core (no `OrthoTreeCoreBase`); `BVHConfiguration<CHILD_NUM = 8>` defaults to 8 children (`SAH_BIN_COUNT = 16`), while `StaticBVHPointND`/`StaticBVHBoxND` aliases default to binary (`CHILD_NUM = 2`) and `StaticBVHN*` aliases default to 8-way (`CHILD_NUM = 8`). Reuses `std::variant<NodeStorage256, NodeStorage65536, NodeStorageGeneral>` and `OrthoTreeQueryBase`. Uses `NodeID = int` and stores per-node `NodeGeometryData` (`minPoint`, `size`). |

---

## 4. Spatial Indexing, Coordinate Math & Morton Bit Layout

- **Grid Rasterization (`detail/si_grid.h` — `GridSpaceIndexing<GA>`)**:
  - Maps `[boxSpace.Min, boxSpace.Max]` onto integer grid coordinates `[0, 2^maxDepthID - 1]`.
  - When `FloatGA::FloatScalar` is `float` and `maxDepthID >= 16`, automatically selects `ForcedDoubleRasterizationFactors` (`double`) via `std::variant` to prevent precision loss at deep subdivisions; otherwise uses `NativeRasterizationFactors`.
- **Morton Encoding (`detail/si_morton.h` — `MortonSpaceIndexing<DIMENSION_NO, MAX_ALLOWED_DEPTH_ID>`)**:
  - `IS_32BIT_LOCATION`: `DIM <= 2` (or `DIM <= 3` when `ORTHOTREE__LOCATIONCODE_32` is defined) → `uint32_t`.
  - `IS_64BIT_LOCATION`: `!IS_32BIT_LOCATION && DIM < 15` → `uint64_t`.
  - High-D (`15 <= DIM <= 63`): non-linear `bitset_arithmetic<DIM * MAX_NONLINEAR_DEPTH_ID + 1>` (`MAX_NONLINEAR_DEPTH_ID = 4`).
  - **`NodeID` Sentinel Bit**: the highest set bit encodes node depth; `MAX_THEORETICAL_DEPTH_ID = (CHAR_BIT * sizeof(NodeID) - 1) / DIM` (e.g., `(64 - 1) / 3 = 21` in 3D).
  - **`CompactLocationData`**: activated when `MAX_ALLOWED_DEPTH_ID <= 19 && DIMENSION_NO == 3` (all other configurations fall back to `GeneralLocationData { LocationID, depth_t }`). Packs the 57-bit 3D `LocationID` into the upper 59 bits (`<< 5`) and the 5-bit `depthID` (`0..31`, including `INVALID_DEPTH = 31`) into the lower 5 bits of a single `uint64_t` (8 bytes instead of 12–16 bytes with alignment padding).
    - **Why `Configuration::MAX_ALLOWED_DEPTH_ID` defaults to `19` instead of `21`**: depth 20–21 requires 60–63 Morton bits, leaving `< 5` bits for `depthID` and disabling compact storage. Keeping the default at `19` halves the location buffer footprint during `Create()` / bulk `Insert()` (better L1/L2 cache density when sorting millions of locations) and turns `Location::IsLess` into a single `uint64_t` comparison (or masked comparison when `!IS_ELEMENT_DEPTH_SPECIFIC`).
  - **Hardware Acceleration**: uses x86-64 BMI2/AVX2 `_pdep_u64` / `_pext_u64` when `ORTHOTREE_BMI2_PDEP_AVAILABLE` is active, with portable bit-interleaving fallback.
- **Tight vs. Loose Box Placement (`detail/si_mortongrid.h` — `MortonGridSpaceIndexing`)**:
  - **Tight (`LOOSE_FACTOR == 1.0`)**: maps `Box.Min` and `Box.Max` to grid cells and finds their Morton LCA (`GetBoxGridID` → `GetRangeLocation`).
  - **Loose (`1.0 < LOOSE_FACTOR <= 2.0`, default `2.0` for boxes)**: places the box by its center cell and coarsest fitting `levelID` (`GetLooseBoxGridData<LOOSE_FACTOR>`), masking the lower `levelID * DIM` bits.
- **Out-of-Modelspace (OoM) Handling (`ALLOW_OUT_OF_SPACE_INSERTION`)**:
  - `true` (default): invalid/OoM grid coordinates map to root `(LocationID{}, depth 0)` and the root bounding box expands to enclose the entity.
  - `false`: maps to `INVALID_DEPTH` (`31`) and rejects out-of-space insertions.

---

## 5. Memory Allocation & Node Geometry Storage

### Dynamic Entity Storage (`detail/memory_resource.h`)

`DynamicHashOrthoTreeCore` avoids per-node `std::vector` heap allocations: each node stores a lightweight `MemorySegment<EntityID>` (`{ PageID pageID, std::span<EntityID> segment }`) backed by a single tree-owned `detail::MemoryResource<EntityID>`.

| Tier (`AllocatorInterface<T>`) | Scope / Trigger | Mechanism |
| :--- | :--- | :--- |
| **`FixedBufferAllocator<T>`** (`m_primary`) | `capacity > 32` (hot path) and `Clone()` target | Single pre-allocated `RawPage<T>` with an address-sorted free list (`std::vector<FreeSegment>`). First-fit `Allocate` (`O(k)`, absorbs slivers `< MIN_SEGMENT_SIZE = 4`), `O(log k)` binary-search `TryToExtend`, and `O(log k)` neighbor-coalescing `DeallocateRange`. |
| **`BucketAllocator<T, 4\|8\|16\|24\|32>`** (`m_bucket4..32`) | Small, frequent allocations (`capacity <= 32`) | Slab-pooled fixed-size buckets (`POOL_SIZE = max(64, 16KB / sizeof(T) / BUCKET_SIZE)`) using bump cursor + free list, in-place extend/shrink up to bucket size, and trailing empty-page reclamation. |
| **`PagedHeapAllocator<T>`** (`m_fallback`) | Overflow for `capacity > 32` when `m_primary` cannot fit | Maintains `std::vector<RawPage<T>>` + page-ID free list; `RawPage::Resize` grows capacity via `clamp(bit_ceil(size), 1.10*size, 1.30*size)`. |

- **`PageID` (`uint32_t`) dispatch encoding**:
  - `0` (`PRIMARY_PAGEID`) → `m_primary`.
  - Bit 31 set (`pageID >= 1u << 31`) → bucket allocator: bits `[30:28]` encode `bucketIndex` (`0..4` for `4, 8, 16, 24, 32`), bits `[27:0]` (`& 0x0FFFFFFF`) encode the local page ID.
  - `1 .. (2^31 - 1)` → `m_fallback` (local page ID `= pageID - 1`).
- **Resizing & compaction**: `IncreaseSegment` / `DecreaseSegment` attempt in-place `TryToExtend` / `TryToShrink` before reallocating and moving/copying elements (`memcpy` / `uninitialized_move_n`). `Clone()` compacts all live segments contiguously into `m_primary` (`PRIMARY_PAGEID`) and resets buckets and fallback.
- **Index width**: `MemoryResource::Index` is `uint32_t` by default, or `uint64_t` when `ORTHOTREE__LARGE_DATASET` is defined.

### Dynamic Node-Map Allocation (`detail/embedded_resource_pmr_map.h`)

- `EmbeddedResourcePmrMap<PmrMap>` pairs `std::pmr::unordered_map` / `std::pmr::map` with a member-owned `std::pmr::unsynchronized_pool_resource m_resource` (declared before `m_data` for safe destruction order) to pool map-node allocations per tree.
- Copy and move constructors/assignments bind `m_data` to the destination object's own `m_resource` and copy/move elements into it, preventing dangling resource pointers.
- Enabled by default on MSVC (`ORTHOTREE_IS_PMR_USED`) unless `ORTHOTREE__DISABLE_PMR` is defined; opt-in on other toolchains via `ORTHOTREE__USE_PMR`.

### Static Tree SoA & Compact Index Storage (`core/types.h`)

`StaticLinearOrthoTreeCore` and `StaticBVHLinearCore` are designed around **compact, cache-friendly SoA arrays** with zero per-node heap allocations: all entity IDs live in a single contiguous `std::vector<EntityID> m_entityStorage`, and node/entity segment indices are narrowed to the smallest integer width that fits at build time via `std::variant<NodeStorage256, NodeStorage65536, NodeStorageGeneral>`:

| Variant | `NodeSegmentIndex` | `EntitySegment` (`begin`, `length`) | Selection Threshold (`IsFit`) | Footprint / Cache Benefit |
| :--- | :--- | :--- | :--- | :--- |
| **`NodeStorage256`** | `uint8_t` (1 B) | `Segment<uint8_t, uint8_t>` (2 B) | `maxNodeCount < 255` and `entityCount < 255` | 4× smaller node/segment metadata (3 B/node) — ideal for small BLAS meshes & L1 residency. |
| **`NodeStorage65536`** | `uint16_t` (2 B) | `Segment<uint16_t, uint16_t>` (4 B) | `maxNodeCount < 65535` and `entityCount < 65535` | 2× smaller metadata (6 B/node) — keeps medium trees compact in L2/L3 cache. |
| **`NodeStorageGeneral`** | `uint32_t` (4 B) | `Segment<storage_index_t, storage_index_t>` (8 B, or 16 B with `ORTHOTREE__LARGE_DATASET`) | General fallback (`>= 65535` nodes or entities) | Full 32-bit (or 64-bit >4B elements) addressing. |

- **Conservative pre-build selection**: `IsFit` checks the upper-bound `maxNodeCount` (`GetMaxPossibleNodeCount(entityCount)` for static octree, `entityCount * 2` for static BVH) and `entityCount` strictly `< max()` up front, avoiding any mid-build widening or reallocation.
- **CSR-style child offsets**: `nodeChildSegmentBegins` is initialized with `{ 1 }` and stores contiguous prefix offsets so node `i`'s children are `[nodeChildSegmentBegins[i], nodeChildSegmentBegins[i + 1])` with no per-node child-count or pointer array; trailing leaf nodes are not padded (`nodeID + 1 >= nodeChildSegmentBegins.size()` implies a leaf).
- **Tradeoff**: dramatic reduction in node-array cache footprint during tight traversal loops at the cost of a lightweight `std::visit` dispatch on `m_nodes`.

### Node Geometry Storage (`core/configuration.h`, `core/ot_base.h`)

- **`NodeGeometryStorage`**:
  - `None`: stores only `m_nominalTreeBox` (plus `m_realTreeBox` when `ALLOW_OUT_OF_SPACE_INSERTION` is `true`); node bounds are computed on demand.
  - `MinPoint`: stores each node's min point and a precomputed depth-indexed `m_nodeSize` table scaled by `LOOSE_FACTOR * 0.5^depthID`.
  - `MBR`: stores each node's minimal bounding rectangle (`minPoint`, `size`), updated on insertion; recommended for loose box trees where nominal child boxes overlap heavily.

---

## 6. Geometry & Entity Adaptation

- **Geometry Adapters** (`adapters/concepts.h`, `adapters/general.h`):
  - Adapters satisfy `BaseGeometryAdapterConcept` (types `Scalar`, `FloatScalar`, `Vector`, `Box`, `Ray`, `Plane`; constants `DIMENSION_NO`, `BASE_TOLERANCE`; coordinate/ray/plane accessors) and `GeometryAdapterConcept` (containment, overlap, plane relation).
  - `GeneralGeometryAdapter<TBaseGeometryAdapter, TDerived = void>` provides all geometric primitives, box/plane/distance/ray-hit math (with optional CRTP `TDerived` dispatch for overriding individual operations such as SIMD/BLAS helpers), and resolves an internal floating-point node/working adapter via `FloatGeometryAdapterOf<GA>` (automatically reusing `GA` with zero conversion whenever `GA::Scalar` is floating-point and `GA::Vector`/`GA::Box` are default-constructible, copy-constructible/assignable, and trivially copyable; otherwise falling back to `GeneralGeometryAdapterND<DIMENSION_NO, FloatScalar>`, or using an explicit `GA::FloatGeometryAdapter`). Plane convention is `origo_distance = dot(normal, any_point_on_plane)`.
- **Entity Adapters** (`core/entity_adapter.h`):
  - `EntityAdapterDefault` decouples `EntityContainer` (owned by `OrthoTreeManaged`) from `EntityContainerView` (passed to `Core`).
  - **`EntityIdStrategy` & Reverse-Map Compaction Nuances** (`ot_dynamic_hash_core.h`):
    - **`ContiguousIndex`** *(default for span/vector containers)*: dense sequential IDs `0..N-1` paired with a contiguous `ReverseMapIndexed` (`std::vector<NodeID>`) for cache-friendly `O(1)` lookup without hashing. On single `Erase`, `DecreaseEntityIDs` scans tree nodes to decrement every stored ID `> erasedID` and `detail::decrementKeys` removes the slot from `m_reverseMap` (`O(N)` per erase); prefer `UpdateIndexes` for batched removals/reindexing.
    - **`StableIndex`**: sequential IDs at creation with the same compact `ReverseMapIndexed` vector, but `Erase` leaves a hole (`m_reverseMap[id] = GetNoneNodeID()`) in `O(1)` without renumbering remaining IDs — trades bounded vector holes for `O(1)` erases while preserving dense array indexing.
    - **`EntityKeyed`** *(default for map containers)*: entities carry arbitrary/sparse keys; uses `ReverseMapKeyed` (hash map) instead of a dense vector, giving `O(1)` erase with no renumbering or unused vector slots at the cost of hash-table overhead.

---

## 7. Serialization, Parallelism, Error Handling & Macros

- **Serialization** (`serialization.h`, `serialization/`): non-intrusive `serialize(TArchive&, T&)` functions using `ORTHOTREE_NVP*` and per-type `SERIALIZED_VERSION_ID`. Built-in `BinaryArchive` and `MsgPackArchive`, plus Boost.Serialization and Cereal compatibility, with STL and adapter specializations under `serialization/stl/` and `serialization/adapters/`.
- **Parallelism**: compile-time `ExecutionTags` (`SEQ_EXEC` / `PAR_EXEC`) map to `std::execution::unsequenced_policy` / `parallel_unsequenced_policy` when `__cpp_lib_execution` is supported.
- **Error Handling**: Expected failures return `std::optional`, `bool`, or result structs; invariant violations use `ORTHOTREE_CRASH_IF` / `assert`. `noexcept` is kept on pure math/indexing helpers, destructors/`Free()`, trivial getters, and genuinely non-allocating moves (static cores), and omitted on allocating/copying APIs, `EmbeddedResourcePmrMap` moves (which re-insert into the destination pool resource), and callback-taking queries/traversals so `std::bad_alloc` and user callback exceptions can propagate (note: parallel execution policies still terminate on exception). Serialization (`serialization.h`, `serialization/`) throws `std::runtime_error` on invalid data or stream errors. For builds that want no exception paths or unwind tables across the binary, compile with `-fno-exceptions` (GCC/Clang) or `/EHs-c-` (MSVC).

### Compile-Time Configuration Macros (`include/orthotree/core/build_config.h`)

| Macro | Effect |
| :--- | :--- |
| `ORTHOTREE__USE_PMR` / `ORTHOTREE__DISABLE_PMR` | Force-enable or disable PMR node containers across platforms. |
| `ORTHOTREE__LOCATIONCODE_32` | Use 32-bit Morton `LocationID` in 3D (max depth ≤ 10). |
| `ORTHOTREE__LARGE_DATASET` | Use 64-bit `serialized_size_t` and `NodeStorageGeneral::EntitySegment` (>4B elements). |
| `ORTHOTREE_INDEX_T__INT` / `__SIZE_T` / `__UINT_FAST32_T` | Override default `uint32_t` `index_t` alias. |
| `ORTHOTREE__PUBLIC_NODE_INTERFACE` | Expose internal node lookup/accessor functions publicly. |
| `ORTHOTREE__PUBLIC_LINEARDATA_INTERFACE` | Expose linear data storage arrays publicly on static trees. |
| `ORTHOTREE__DEBUG_CHECKS` | Enable extra runtime consistency assertions (e.g., Core sync checks). |
