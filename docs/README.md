# Documentation

## Introduction
OrthoTree is a generic geometric data structure that represents coordinate space recursively. For storage and structural representation, it only handles Axis-Aligned Bounding Boxes (AABBs) and points. Other geometries, such as rays and planes, are used for search and querying operations.

For ease of use, the library provides several aliases for common configurations (e.g., `OctreePoint`, `OctreeBox`, `QuadtreePoint`, `QuadtreeBox`). See [core/ot_aliases.h](../include/orthotree/core/ot_aliases.h) and [core/bvh_aliases.h](../include/orthotree/core/bvh_aliases.h).

## Code structure
* Main header files
  * **octree.h**: Main header file for OrthoTree-based solution.
  * **bvh.h**: Main header file for static BVH solution.
  * **Serialization** (`serialization.h`, `serialization/*.h`): Serialization-related files. See [Serialization](#serialization).
  * **Adapters** (`adapters/*.h`): Adapters map user-defined or third-party geometric types (vector, box) to the generic concepts required by OrthoTree. Ready-made adapters exist for GLM, Eigen, Unreal, CGAL, etc.
* Internal files
  * **`core/`**: Strongly connected Core functionalities for internal use.
    * **Static OrthoTree Core** (`core/ot_static_linear_core.h`): An immutable, linear memory layout orthotree. It is built once and cannot be modified (no insertion/removal after build), but it provides the highest cache coherency and fastest query performance. Best for static environments and one-time spatial setups. It aims minimal memory footprint. E.g: `StaticOctreeBox`
    * **Dynamic OrthoTree Core** (`core/ot_dynamic_hash_core.h`): A mutable tree structure based on a hashing approach. It allows adding, removing, and updating entities dynamically at runtime. Best for changing environments, simulators, and physics engines. E.g: `OctreeBox` (`DynamicOrthoTreeBase`)
    * **Static BVH Core** (`core/bvh_static_linear_core.h`): An immutable, linear memory layout, binned SAH bvh-tree. It is built once and cannot be modified (no insertion/removal after build), but it provides the highest cache coherency and fastest query performance. Best for static environments and one-time spatial setups. It aims minimal memory footprint. E.g: `StaticBVHBox3D`
    * **Query** layer (`core/ot_query.h`): It is an additional layer on top of the cores. Contains the geometric search algorithms that operate on the trees, such as Range search, Collision detection, K-Nearest Neighbors (KNN), and Raycasting. With the proper interface it can be used for other types of Cores (e.g., BVH, RTree, etc.).
    * **Managed** (`core/ot_managed.h`): High-level wrapper classes (e.g., `OctreePointM`) that manage both the tree structure and the user's entity storage. They provide a simpler, object-oriented API for interacting with the tree.
  * **`detail/`**: Other utilities.
  * **`serialization/`**: Serialization related files.

> [!CAUTION]
> **Core types**: Tree cores do not store `Entities`, just `EntityID`s. Usage requires attention to the proper updating order: if element geometries are modified before calling `Update` or `Insert`, the overflowing mechanism may find elements that do not geographically fit in the current node.
> **Typical issues**: Modifying an element's geometry without updating the tree, forgetting to add an element, or overwriting an existing entity's geometry before it is removed from the tree.
> Debug asserts will try to guide you in the case of misuse, with messages like: *"Existing entities are out-of-sync with the tree. Client code may have modified the geometry of the existing entities without updating the tree."*
> **Recommendation**: It is safer to use the `Managed` wrapper types, which manage this fragility automatically.

### Design notes
* **Error handling**: Expected failures do not throw internal exceptions and are communicated via `std::optional`, `bool`, or result structs; invariant violations use `ORTHOTREE_CRASH_IF` / `assert`. `noexcept` is kept on pure math/indexing helpers, destructors/`Free()`, trivial getters, and genuinely non-allocating moves (static cores). It is omitted on allocating/copying APIs, `EmbeddedResourcePmrMap` moves (when PMR is enabled, moves re-insert into the destination pool resource), and callback-taking queries/traversals so `std::bad_alloc` and user callback exceptions can propagate *(note: parallel execution policies still terminate on exception)*. Serialization (`serialization.h`, `serialization/`) throws `std::runtime_error` on invalid data or stream errors. If you want zero unwind tables and no exception paths across the binary (and do not use throwing serialization/callbacks), compile with `-fno-exceptions` (GCC/Clang) or `/EHs-c-` (MSVC).
* Header only implementation.
* Node interface is not public by default.

## Adapt to your use-case

OrthoTree is a generic data structure that can be adapted to work with any geometrical system and any entity type. The two main adaptation points are: defining how OrthoTree identifies and accesses your **entities**, and mapping your **geometry types** to the OrthoTree concepts through an adapter.

### Entity adapting

An entity typically consists of its geometry (e.g., a bounding box) and potentially some metadata (e.g., user flags, pointers, identifiers). OrthoTree operates purely on the structural geometry, whereas the client code uses mathematical or physical attributes associated with the entity. 

To bridge this gap, OrthoTree tracks entities using an `EntityID`. The client stores the metadata directly, and uses the `EntityID` returned by queries to access it.
* `EntityID` must be *trivially copyable*, but it does not need to be *default constructible*. It is typically a fundamental integer type or a lightweight handle, but it can be any type that can be *hash-able* with a client-provided `hash` function. *It is recommended to use the smallest possible type to minimize memory usage.*
* The `Entity` itself must be *movable* if the `OrthoTreeManaged` is used, enabling construction and reorganization of the tree internals.

The `EntityAdapter` also may contain container mutation functions. These are used by `OrthoTreeManaged` internally to know how to insert, append, or assign elements into the specific custom container type used by the client.

For a full reference implementation, see [entity_adapter.h](../include/orthotree/core/entity_adapter.h) which defines `EntityAdapterDefault`, `PointEntitySpanAdapter`, `BoxEntitySpanAdapter`, and map-based variants.

`ENTITY_ID_STRATEGY` [EntityIdStrategy]: Entity adapter is designed for both map-based and span-based entity storage, latter does not require keying. 
* `ContiguousIndex`: [default for span-based storage] Index-based ID, and the tree actively maintains the continuity of indexes (e.g. by decrementing the EntityID of the following elements on removal). Index-based storage is typically implemented using `std::vector` or `std::span`.
* `StableIndex`: Index-based ID, contiguous upon creation, but removals may create "holes", keeping remaining indexes stable. Index-based storage is typically implemented using `std::vector` or `std::span`, but indexing in the tree will not be mutated on removal.
* `EntityKeyed`: [default for map-based storage] The entity itself contains the ID. (e.g., std::pair<EntityID, Entity> in an std::unordered_map entity container)

#### Quick Recipe: Adapt Your Own `std::vector<MyObject>`

If your application already owns a `std::vector<MyObject>` (each having a bounding box or point member), you can wire it directly into a non-owning `Core` tree without copying your objects:

```cpp
#include "orthotree/octree.h"
#include "orthotree/bvh.h"

struct MyObject {
  int id;
  OrthoTree::BoundingBox3D bounds;
};

struct MyObjectEntityAdapter {
  using EntityContainer     = std::vector<MyObject>;
  using EntityContainerView = std::span<MyObject const>;
  using Entity              = MyObject;
  using EntityID            = OrthoTree::index_t;
  using Geometry            = OrthoTree::BoundingBox3D;
  using Hash                = std::hash<EntityID>;

  static constexpr auto GEOMETRY_TYPE      = OrthoTree::GeometryType::Box;
  static constexpr auto ENTITY_ID_STRATEGY = OrthoTree::EntityIdStrategy::ContiguousIndex;

  static constexpr Entity const&   GetEntity(EntityContainerView v, EntityID id) noexcept { return v[id]; }
  static constexpr Geometry const& GetGeometry(EntityContainerView v, EntityID id) noexcept { return v[id].bounds; }
  static constexpr Geometry const& GetGeometry(Entity const& e) noexcept { return e.bounds; }
  static constexpr std::size_t     GetEntityCount(EntityContainerView v) noexcept { return v.size(); }
  static constexpr EntityID        GetEntityID(EntityContainerView v, Entity const& e) noexcept { return static_cast<EntityID>(&e - v.data()); }
};

using MyDynamicOctree = OrthoTree::DynamicOrthoTreeBase<MyObjectEntityAdapter, OrthoTree::GeneralGeometryAdapterND<3>, OrthoTree::BoxConfiguration<true>>;
using MyStaticOctree  = OrthoTree::StaticOrthoTreeBase<MyObjectEntityAdapter, OrthoTree::GeneralGeometryAdapterND<3>, OrthoTree::BoxConfiguration<true>>;
using MyStaticBVH     = OrthoTree::StaticBVHLinearBase<MyObjectEntityAdapter, OrthoTree::GeneralGeometryAdapterND<3>, OrthoTree::BVHConfiguration<>>;

// Usage (zero copies of your objects):
// std::vector<MyObject> objects = ...;
// MyStaticBVH bvh(objects);
// auto hits = bvh.RayIntersectedAll(ray, objects);
```

#### `EntityAdapter` Contract Reference

| Member | Required For | Purpose |
| :--- | :--- | :--- |
| `EntityContainer`, `EntityContainerView`, `Entity`, `EntityID`, `Geometry`, `Hash` | Core & Managed | Core type bindings (`EntityID` must be trivially copyable). |
| `GEOMETRY_TYPE`, `ENTITY_ID_STRATEGY` | Core & Managed | `GeometryType::Point\|Box`; `ContiguousIndex\|StableIndex\|EntityKeyed`. |
| `GetEntity(view, id)` | Core (entity testers) & Managed | Retrieve entity by `EntityID`. |
| `GetGeometry(view, id)` & `GetGeometry(entity)` | Core & Managed | Extract `Point` or `Box` geometry (`noexcept`). |
| `GetEntityCount(view)` | Core & Managed | Number of entities in container view. |
| `GetEntityID(view, entity)` | Core & Managed | Compute/extract `EntityID` for an entity in `view`. |
| `GetEntityID(entity)` | `EntityKeyed` only | Extract embedded `EntityID` without the container view. |
| `Insert(container, entity)`, `Erase(container, id)`, `Exchange(container, id, entity)`, `Clear(container)`, `Contains(container, id)` | Managed only | Container lifecycle mutations used by `OrthoTreeManaged`. |
| `SetGeometry(entity, geom)` | Managed (`Move()` only) | Mutate stored geometry in-place when calling `OrthoTreeManaged::Move()`. |

<details><summary>Complex adapter example</summary>


```C++
    // Non-default constructible geometry
    struct RigidPoint
    {
      float x, y;
      RigidPoint() = delete;
      constexpr RigidPoint(float x, float y)
      : x(x)
      , y(y)
      {}
    };

    struct RigidBox
    {
      RigidPoint Min, Max;
      RigidBox() = delete;
      constexpr RigidBox(RigidPoint min, RigidPoint max)
      : Min(min)
      , Max(max)
      {}
    };

    // Complex EntityID
    struct GameObjectID
    {
      int teamId;
      int unitId;
      auto operator<=>(GameObjectID const&) const = default;
    };

    struct GameObjectIDHash
    {
      std::size_t operator()(GameObjectID const& id) const noexcept { return std::hash<int>()(id.teamId) ^ (std::hash<int>()(id.unitId) << 1); }
    };

    // Abstract Move-Only Entity
    class IGameObject
    {
    public:
      virtual ~IGameObject() = default;
      virtual RigidBox const& GetBounds() const = 0;
    };

    class Enemy : public IGameObject
    {
      RigidBox bounds;
      // +visibility, etc

    public:
      Enemy(RigidBox b)
      : bounds(std::move(b))
      {}
      Enemy(Enemy const&) = delete;
      Enemy& operator=(Enemy const&) = delete;
      Enemy(Enemy&&) = default;
      Enemy& operator=(Enemy&&) = default;

      virtual RigidBox const& GetBounds() const override { return bounds; }
    };

    // Geometry adapter
    struct CustomRigidGeometryAdapter
    {
      using Scalar = float;
      using FloatScalar = float;
      using Vector = RigidPoint;
      using Box = RigidBox;
      struct Ray
      {
        RigidPoint Origin;
        RigidPoint Direction;
      };
      struct Plane
      {
        float OrigoDistance;
        RigidPoint Normal;
      };

      static constexpr OrthoTree::dim_t DIMENSION_NO = 2;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

      static constexpr Vector MakePoint() noexcept { return RigidPoint(0.0f, 0.0f); };
      static constexpr Box MakeBox() noexcept { return RigidBox(RigidPoint(0.0f, 0.0f), RigidPoint(0.0f, 0.0f)); };

      static constexpr float GetPointC(RigidPoint const& pt, OrthoTree::dim_t i) noexcept { return i == 0 ? pt.x : pt.y; }
      static constexpr void SetPointC(RigidPoint& pt, OrthoTree::dim_t i, float v) noexcept
      {
        if (i == 0)
          pt.x = v;
        else
          pt.y = v;
      }

      static constexpr void SetBoxMinC(RigidBox& box, OrthoTree::dim_t i, float v) noexcept { SetPointC(box.Min, i, v); }
      static constexpr void SetBoxMaxC(RigidBox& box, OrthoTree::dim_t i, float v) noexcept { SetPointC(box.Max, i, v); }
      static constexpr float GetBoxMinC(RigidBox const& box, OrthoTree::dim_t i) noexcept { return GetPointC(box.Min, i); }
      static constexpr float GetBoxMaxC(RigidBox const& box, OrthoTree::dim_t i) noexcept { return GetPointC(box.Max, i); }

      static constexpr Vector const& GetRayDirection(Ray const& ray) noexcept { return ray.Direction; }
      static constexpr Vector const& GetRayOrigin(Ray const& ray) noexcept { return ray.Origin; }

      static constexpr Vector const& GetPlaneNormal(Plane const& plane) noexcept { return plane.Normal; }
      static constexpr Scalar GetPlaneOrigoDistance(Plane const& plane) noexcept { return plane.OrigoDistance; }
    };

    using CustomGeometryAdapter = OrthoTree::GeneralGeometryAdapter<CustomRigidGeometryAdapter>;

    // EntityAdapter
    using GameObjectContainer = std::unordered_map<GameObjectID, std::unique_ptr<IGameObject>, GameObjectIDHash>;
    using GameObjectContainerView = GameObjectContainer const&;

    struct GameObjectEntityAdapter
    {
      using EntityContainer = GameObjectContainer;
      using EntityContainerView = GameObjectContainerView;
      using Entity = std::pair<GameObjectID const, std::unique_ptr<IGameObject>>;
      using EntityID = GameObjectID;
      using Geometry = RigidBox;
      using Hash = GameObjectIDHash;

      static constexpr OrthoTree::GeometryType GEOMETRY_TYPE = OrthoTree::GeometryType::Box;
      static constexpr OrthoTree::EntityIdStrategy ENTITY_ID_STRATEGY = OrthoTree::EntityIdStrategy::EntityKeyed;

      static Entity const& GetEntity(EntityContainerView entities, EntityID const& entityID) noexcept { return *entities.find(entityID); }
      static constexpr EntityID GetEntityID(Entity const& entity) noexcept { return entity.first; }
      static constexpr EntityID GetEntityID(EntityContainerView /*entities*/, Entity const& entity) noexcept { return entity.first; }

      static Geometry const& GetGeometry(EntityContainerView entities, EntityID const& entityID) noexcept
      {
        return entities.at(entityID)->GetBounds();
      }
      static constexpr Geometry const& GetGeometry(Entity const& entity) noexcept { return entity.second->GetBounds(); }

      static std::size_t GetEntityCount(EntityContainerView entities) noexcept { return entities.size(); }

      static EntityID Insert(EntityContainer& entities, Entity&& entity) noexcept
      {
        auto [it, _] = entities.emplace(std::move(entity));
        return it->first;
      }

      static void Erase(EntityContainer& entities, EntityID entityID) noexcept { entities.erase(entityID); }

      static auto Exchange(EntityContainer& entities, EntityID entityID, Entity&& entity) noexcept
      {
        auto it = entities.find(entityID);
        return Entity{ entityID, std::exchange(it->second, std::forward<decltype(entity.second)>(entity.second)) };
      }

      static void Clear(EntityContainer& entities) noexcept { entities.clear(); }

      static bool Contains(EntityContainer& entities, EntityID entityID) noexcept { return entities.contains(entityID); }
    };


    using QuadtreeGameObjects = OrthoTree::OrthoTreeBase<GameObjectEntityAdapter, CustomGeometryAdapter, OrthoTree::BoxConfiguration<true>>;
    using QuadtreeGameObjectsM = OrthoTreeManaged<QuadtreeGameObjects>;

```
</details>


### Geometrical system adapting

A geometrical system simply represents the mathematical types (Vector/Point, Box, Ray, etc.) you use, which is strictly separate from the custom entities that hold metadata. You must map your geometry types to the generic concepts required by OrthoTree through an Adapter.

Geometrical elements should be constructible using user-provided functions (e.g., as defined in the `BaseGeometryAdapterConcept`).

For an integration example using standard bounding boxes and custom points, you can review the adapters (E.g., [adapters/xyz.h](../include/orthotree/adapters/xyz.h)).

```C++
#include "orthotree/adapters/general.h"
#include "orthotree/octree.h"


using xy_geometry_type = BasicTypesXYZ::float_t;
using XYPoint2D = BasicTypesXYZ::Point2D;
using XYBoundingBox2D = BasicTypesXYZ::BoundingBox2D;
using XYRay2D = BasicTypesXYZ::Ray2D;
using XYPlane2D = BasicTypesXYZ::Plane2D;

struct XYBaseGeometryAdapter
{
  using Scalar = xy_geometry_type;
  using FloatScalar = xy_geometry_type;
  using Vector = XYPoint2D;
  using Box = XYBoundingBox2D;
  using Ray = XYRay2D;
  using Plane = XYPlane2D;

  static constexpr dim_t DIMENSION_NO = 2;
  static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

  static constexpr XYPoint2D MakePoint() noexcept { return {}; };
  static constexpr XYBoundingBox2D MakeBox() noexcept { return {}; };

  static constexpr xy_geometry_type GetPointC(XYPoint2D const& pt, dim_t dimensionID) noexcept
  {
    switch (dimensionID)
    {
    case 0: return pt.x;
    case 1: return pt.y;
    default: assert(false); std::terminate();
    }
  }

  static constexpr void SetPointC(XYPoint2D& pt, dim_t dimensionID, xy_geometry_type value) noexcept
  {
    switch (dimensionID)
    {
    case 0: pt.x = value; break;
    case 1: pt.y = value; break;
    default: assert(false); std::terminate();
    }
  }


  static constexpr void SetBoxMinC(XYBoundingBox2D& box, dim_t dimensionID, xy_geometry_type value) noexcept { 
    SetPointC(box.Min, dimensionID, value); 
  }
  static constexpr void SetBoxMaxC(XYBoundingBox2D& box, dim_t dimensionID, xy_geometry_type value) noexcept { 
    SetPointC(box.Max, dimensionID, value); 
  }
  static constexpr xy_geometry_type GetBoxMinC(XYBoundingBox2D const& box, dim_t dimensionID) noexcept { 
    return GetPointC(box.Min, dimensionID); 
  }
  static constexpr xy_geometry_type GetBoxMaxC(XYBoundingBox2D const& box, dim_t dimensionID) noexcept { 
    return GetPointC(box.Max, dimensionID); 
  }

  static constexpr XYPoint2D const& GetRayDirection(XYRay2D const& ray) noexcept { return ray.Heading; }
  static constexpr XYPoint2D const& GetRayOrigin(XYRay2D const& ray) noexcept { return ray.BasePoint; }

  static constexpr XYPoint2D const& GetPlaneNormal(XYPlane2D const& plane) noexcept { return plane.Normal; }
  static constexpr xy_geometry_type GetPlaneOrigoDistance(XYPlane2D const& plane) noexcept { return plane.OrigoDistance; }
};

using XYGeometryAdapter = GeneralGeometryAdapter<XYBaseGeometryAdapter>;

// Compile-time concept verification:
static_assert(BaseGeometryAdapterConcept<XYBaseGeometryAdapter, 2, XYPoint2D, XYBoundingBox2D, XYRay2D, XYPlane2D, xy_geometry_type, xy_geometry_type>);
static_assert(GeometryAdapterConcept<XYGeometryAdapter, 2, XYPoint2D, XYBoundingBox2D, XYRay2D, XYPlane2D, xy_geometry_type, xy_geometry_type>);

// Wire into Dynamic Octree, Static Octree, Static BVH, or Managed wrappers:
using QuadtreePoint       = DynamicOrthoTreeBase<PointEntitySpanAdapter<XYPoint2D>, XYGeometryAdapter, PointConfiguration<>>;
using StaticQuadtreePoint = StaticOrthoTreeBase<PointEntitySpanAdapter<XYPoint2D>, XYGeometryAdapter, PointConfiguration<>>;
using StaticBVHPoint      = StaticBVHLinearBase<PointEntitySpanAdapter<XYPoint2D>, XYGeometryAdapter, BVHConfiguration<>>;
using QuadtreePointM      = OrthoTreeManaged<QuadtreePoint>;

template<bool IS_LOOSE_TREE = true>
using QuadtreeBox = DynamicOrthoTreeBase<BoxEntitySpanAdapter<XYBoundingBox2D>, XYGeometryAdapter, BoxConfiguration<IS_LOOSE_TREE>>;
```

#### Geometry Adapter Checklist & Critical Invariants

When writing a custom geometry adapter (for your own engine or a third-party math library), verify these rules:

* **Plane sign convention**: `GetPlaneOrigoDistance(plane)` **must** follow `origo_distance = dot(normal, any_point_on_plane)`. Libraries that store `d` in `dot(normal, p) + d = 0` (such as Eigen's `Hyperplane::offset()`) must **negate** it (`return -plane.offset();`). Plane normals and ray directions passed to queries must be normalized.
* **`MakePoint()` and `MakeBox()`**: Even though `BaseGeometryAdapterConcept` does not directly check them, `GeneralGeometryAdapter` and internal node/grid math call `MakePoint()` and `MakeBox()`. They must return **zero-initialized** coordinates/bounds (for example, Eigen vectors are uninitialized by default and Unigine `BoundBox` is inverted by default—return `Vector::Zero()` / `Box(Zero, Zero)` explicitly).
* **`noexcept` and `constexpr`**: Mark all coordinate, ray, and plane accessors `noexcept` (and `constexpr` when possible). When `FloatGeometryAdapterOf<GA>` converts non-trivial or integral user types, these accessors run inside tight loops.
* **Integral `Scalar` types**: `FloatScalar` must always be floating-point (e.g., `using FloatScalar = std::conditional_t<std::is_floating_point_v<Scalar>, Scalar, float>;`) and `BASE_TOLERANCE` must be of type `FloatScalar`.
* **Zero-copy vs. fallback (`FloatGeometryAdapterOf<GA>`)**: If `Scalar` is floating-point matching `FloatScalar` and `Vector`/`Box` are default-constructible, copy-constructible/assignable, and trivially copyable, OrthoTree uses `GA` directly for internal node math with zero conversion. Otherwise it automatically falls back to `GeneralGeometryAdapterND<DIMENSION_NO, FloatScalar>` internally—so non-default-constructible (`RigidPoint`), non-trivially-copyable (`CGAL`), or integer types work seamlessly.
* **High-performance native/SIMD overrides (optional CRTP)**: To replace generic loops with native SIMD/BLAS routines (see [adapters/eigen.h](../include/orthotree/adapters/eigen.h) and [adapters/unreal.h](../include/orthotree/adapters/unreal.h)), inherit via CRTP:
  ```cpp
  struct MyFastGeometryAdapter : OrthoTree::GeneralGeometryAdapter<MyBaseGeometryAdapter, MyFastGeometryAdapter>
  {
    // Override any subset of hot operations; everything else falls back to GeneralGeometryAdapter:
    // Add, Subtract, Multiply, Size2, Size, Dot, Distance2, Distance, MinMaxDistance,
    // ArePointsEqual, AreBoxesEqual, IsNormalizedVector, MoveBox,
    // DoesBoxContainPoint, AreBoxesOverlapped, AreBoxesOverlappedStrict, GetPointPlaneRelation
  };
  ```
* **Concept `static_assert`**: Always verify both `BaseGeometryAdapterConcept<...>` and `GeometryAdapterConcept<...>` (from [adapters/concepts.h](../include/orthotree/adapters/concepts.h)) to catch signature mismatches at compile time.

Default geometrical base elements
```C++
  using BaseGeometryType = double;
  using Vector1D = OrthoTree::VectorND<1, BaseGeometryType>;
  using Vector2D = OrthoTree::VectorND<2, BaseGeometryType>;
  using Vector3D = OrthoTree::VectorND<3, BaseGeometryType>;
  using Point1D = OrthoTree::PointND<1, BaseGeometryType>;
  using Point2D = OrthoTree::PointND<2, BaseGeometryType>;
  using Point3D = OrthoTree::PointND<3, BaseGeometryType>;
  using BoundingBox1D = OrthoTree::BoundingBoxND<1, BaseGeometryType>;
  using BoundingBox2D = OrthoTree::BoundingBoxND<2, BaseGeometryType>;
  using BoundingBox3D = OrthoTree::BoundingBoxND<3, BaseGeometryType>;
  using Ray2D = OrthoTree::RayND<2, BaseGeometryType>;
  using Ray3D = OrthoTree::RayND<3, BaseGeometryType>;
  using Plane2D = OrthoTree::PlaneND<2, BaseGeometryType>;
  using Plane3D = OrthoTree::PlaneND<3, BaseGeometryType>;
```


### Included geometry adapters
The following geometry adapters are included in the library:
* `general.h`: General geometry adapter (supports optional CRTP `TDerived` parameter for overriding geometric operations).
* `eigen.h`: Eigen geometry adapter. Use `ORTHOTREE_EIGEN_INCLUDE` to specify the path to Eigen headers.
* `glm.h`: GLM geometry adapter. Use `ORTHOTREE_GLM_INCLUDE` to specify the path to GLM headers.
* `cgal.h`: CGAL geometry adapter. Use `ORTHOTREE_CGAL_INCLUDE` if you want to manually include CGAL headers.
* `boost.h`: Boost geometry adapter. Use `ORTHOTREE_BOOST_INCLUDE` to specify the path to Boost headers.
* `unreal.h`: Unreal Engine geometry adapter. Use `ORTHOTREE_UNREAL_INCLUDE` to specify the path to Unreal Engine headers.
* `unigine.h`: UNIGINE Engine geometry adapter. Use `ORTHOTREE_UNIGINE_MATHLIB_INCLUDE` and `ORTHOTREE_UNIGINE_BOUNDS_INCLUDE` to specify custom header paths.
* `xyz.h`: Adapter for simple `struct { x, y, z }` types.

#### int-based Scalar
The int-based Scalar requires Float-cast on every geometrical checks, therefore its usage could bring some performance drawbacks.
E.g. Let assume the model is based on some kind of pixel representation: Meanwhile, in a range search pixel-based tolerance would perfectly fine, in a ray search would not. Therefore the most robust solution is a float-based tolerance handling with float casting the underlying Scalar type.

#### float-based Scalar
When using standard floating-point coordinates, the library handles potential precision issues internally. Specifically, if `maxDepthID` is larger than 16, the system automatically resolves numerical inaccuracies during Morton code calculation by casting to `double`. As a client, you should only be aware of the minor performance impact of this internal casting, rather than worrying about spatial precision loss during grid quantization.

#### Tolerance handling
The library defines a `BASE_TOLERANCE` trait in the adapters to handle the standard epsilon needed for safe floating-point arithmetic. If you are using integer coordinates, you must still specify a corresponding floating-point type (`FloatScalar`) and a `BASE_TOLERANCE` for precise raycasting and overlap checks.

## Settings and Configuration

### Configuration
`ALLOW_OUT_OF_SPACE_INSERTION`: [default: true] If true, the tree will allow insertion of entities that are outside the tree's bounding box. This can be useful for dynamic datasets where the tree's bounding box needs to grow with the data. Out of space entities are stored in the root. Real size of the tree will be adjusted due to the elements. If false, insertion will fail if the entity is outside the tree's bounding box.

`LOOSE_FACTOR`: [default: `1.0` in `Configuration`; `2.0` in `BoxConfiguration<true>`] **Looseness factor**, a loose tree enlarges each node's bounding box by a factor, so that an entity can fit entirely within a single node even if it straddles a split boundary. `1.0` means no enlargement (regular, tight octree). `2.0` (the recommended value for box trees with ray-picking) doubles each node's size. For AABB-based trees 2.0 loose tree is the default.
   * *Advantage*: faster insertion and better spatial locality for overlapping geometries, because the elements could be inserted into the level of the tree where they fit by size, not by position. 
   * *Disadvantage*: during queries, more nodes may be visited due to overlapping node boundaries, increasing query cost. To counteract this, **MBR** *node geometry storage* could be used. See `NODE_GEOMETRY_STORAGE`.

`DEFAULT_TARGET_ELEMENT_NUM_IN_NODES`: Target element count in the nodes. It controls the node overflow behavior. 
  * Small number causes deeper tree, slowing down the creation and the searches
  * Large number causes too many tests during the searches.

`NODE_GEOMETRY_STORAGE`: Geometry of the nodes can be compacted.
  * `None`:     Node does not contain geometry information, every geometry queries requires its calculation.
  * `MinPoint`: Node contains only the min-point. Node sizes are stored level-wise.
  * `MBR`:      Node contains the min-point and the size of the *minimal bounding rectangle*. It requires calculation on every insertion. 
                Single-entity removal/update does not shrink it (MBR grows until the node limit), whereas **batch `Update()`** recomputes and tightens MBRs on affected nodes and ancestors. Recommended for Loose trees, where the node overlapping would be large.

`MAX_ALLOWED_DEPTH_ID`: [default: 19] Compile-time hard depth limit of the tree. It determines type of the LocationID (uint32_t or uint64_t) and certain internal simplifications. Runtime `maxDepthID` is also still available to customize the same tree type for the task.

`USE_REVERSE_MAPPING`: [default: `false` in `Configuration`; `true` in `PointConfiguration` and `BoxConfiguration`] **Reverse mapping**, when enabled, maintains a secondary map from each `EntityID` directly to its containing node. This makes `Erase()` and `Update()` O(1) instead of O(N), at the cost of additional memory. Recommended for dynamic datasets with frequent removals or large entity number. Static tree ignores this flag. It has large impact on creation/insertion time and memory usage.
> [!TIP]
> If the original entity is still available at the time of the `Update()`/`Erase()` (`Managed` types have this capability), it can be used to find the related node in O(1) time, it may be more advantageous for the overall system performance than the reverse-mapping.

`UMapNodeContainer` / `MapNodeContainer`: **Custom node containers**, by default, the tree nodes are stored in an `std::unordered_map` under 15D (`DIM < 15`), and `std::map` for 15D and above (`15 <= DIM <= 63`). This can be replaced with any drop-in compatible associative container (e.g., Abseil's `flat_hash_map`) by overriding the `UMapNodeContainer` template alias in a custom `Configuration`.

While the `OrthoTree::detail` namespace is reserved for internal implementation details, SFINAE can be utilized as a fallback to extend support for custom container-related functions.

For latest version with the all available parameters see the [configuration.h](../include/orthotree/core/configuration.h).

Recommended usage: The Configuration parameters could be changed time-to-time, the recommended usage is inheritance with overridden parameters.
```C++
  struct UserDefinedConfigurationForBox : BoxConfiguration<true>
  {
    // Overridden parameters:
    static constexpr bool ALLOW_OUT_OF_SPACE_INSERTION = false;
    static constexpr std::size_t DEFAULT_TARGET_ELEMENT_NUM_IN_NODES = 10;
  };
```

### Compile-time flags
Configuration can be further tuned using macros defined in [build_config.h](../include/orthotree/core/build_config.h). Define these before including the library headers:
* `ORTHOTREE__PUBLIC_NODE_INTERFACE`: Expose node-related internal functions.
* `ORTHOTREE__PUBLIC_LINEARDATA_INTERFACE`: Expose linear internal data on static trees.
* `ORTHOTREE__DEBUG_CHECKS`: Enable internal debug assertions.
* `ORTHOTREE__USE_PMR`: Force use of Polymorphic Memory Resources (default for MSVC) with the default Configuration.
* `ORTHOTREE__DISABLE_PMR`: Disable PMR usage on all platforms.
* `ORTHOTREE__LOCATIONCODE_32`: Use 32-bit location codes (sufficient for depths < 10, otherwise 64-bit is used).
* `ORTHOTREE__LARGE_DATASET`: Over 4 billion elements in the tree use 64bit index type for memory resource.
* `ORTHOTREE_INDEX_T__INT` / `ORTHOTREE_INDEX_T__SIZE_T` / `ORTHOTREE_INDEX_T__UINT_FAST32_T`: Specify the underlying type for `index_t`.

## Creation, Insertion and Updates

The dynamic tree and managed container offer various ways to insert elements, depending on the need for maintaining balance and uniqueness.

### `Create()`/ Constructors

`Create()` and the parameterized constructors are designed for bulk insertion (e.g., opening a model with a huge dataset, followed by smaller edits later). Using `ExecutionTags::Parallel`, the creation process can be effectively multi-threaded.

### `Insert()` / `InsertIntoLeaf()`

> [!WARNING]
> Insert functions (other than bulk insert) should only be used *after* `Init()` or `Create()`. These initialization functions define the initial tree spatial boundaries (modelspace domain). 
> *Note:* The default constructor is provided for flexibility and easy adaptation, but it requires manual initialization to prevent misuse.

Insertion logic revolves around handling node overflows:
* `Insert()` provides the standard insertion method, automatically rebalancing and splitting the tree when nodes overflow. 
* `InsertIntoLeaf()` allows forcing elements into leaf nodes without node splitting. Its behavior is governed by the `InsertionMode` enum:
  * `InsertionMode::Balanced`: Uses standard balanced `Insert()` (Not applicable directly to `InsertIntoLeaf()`, but used as the default enum option in containers).
  * `InsertionMode::LowestLeaf`: Inserts the element into the bottom-most leaf node that geographically houses it.
  * `InsertionMode::ExistingLeaf`: Inserts the element into the deepest already-existing leaf node, avoiding the creation of deeper nodes.

Recommended insert usage:
```C++
  Point3D p = {};
  auto entityID = workingPoints.size();
  if (coreTree.Insert(entityID, p, workingPoints))
    workingPoints.push_back(p);
```

> [!WARNING]
> Do not intermix `Insert()` with `InsertIntoLeaf()` calls. `Insert()` will not split a node if it already has child nodes. Since `InsertIntoLeaf(LowestLeaf)` unconditionally creates child nodes, subsequent overflow-based splits for parent elements might not trigger. Furthermore, `Insert()` assumes that only the currently inserted element causes an overflow, whereas `InsertIntoLeaf(ExistingLeaf)` can silently overflow nodes with multiple elements.

High-level wrappers like the `OrthoTreeManaged` typically use the `Add()` or `Update()` interface, taking the `InsertionMode` enum as a parameter to route internally to `Insert()` or `InsertIntoLeaf()`.

Managed tree example:
```C++
  std::optional<EntityID> entityID = managedTree.Add(Point3D{...}/*, InsertionMode::Balanced*/);
```

### Bulk `Insert()`
There is an `Insert` overload intended for bulk-insertion purposes. Passing an array or range of elements to `Insert` performantly integrates everything into the tree simultaneously, significantly reducing initialization and loading times.

### `InsertUnique()`

`InsertUnique()` adds an element only if an overlapping geometry is not already present in the tree. Because it iterates existing geometry to ensure uniqueness, you must execute the verification *before* adding the geometry to your underlying storage.

> [!CAUTION]
> Do not add the element to your `storedEntities` vector (dense, non-entity-keyed containers) before calling `InsertUnique()`. Provide the potential new geometry directly to the function instead.

Example of correct `InsertUnique()` usage:
```cpp
auto newEntityID = storedEntities.size();
if (tree.InsertUnique(newEntityID, newEntityGeometry, storedEntities, tolerance)) {
  storedEntities.emplace_back(newEntityGeometry);
}
```

### `Update()` / `Erase()`

`Erase()` removes the `EntityID` from the tree, `Update()` removes from old node and add to the new node.
The following strategies are used:
* If `USE_REVERSE_MAPPING` is active in the `Configuration`: Related node can be found in `O(1)` time.
* If the original entity is supplied to the function: Related node can be found in `O(1)` time.
* If there is no additional information: Linear search will happen `O(N)`.
Using wrappers like `OrthoTreeManaged` will securely update / erase the entity from both your underlying collection and the tree structure simultaneously.


It returns `true` if the entity was updated, `false` otherwise. 
* If the entity is not found, it returns `false`.
* If `ALLOW_OUT_OF_SPACE_INSERTION` is disabled and the entity is not in the handled range, it returns `false`, and the original entity is removed.

> [!CAUTION]
> Do not update the entity in your underlying storage before calling `Update()`. Provide the potential new geometry directly to the function instead. It could cause issues during node overflow. 

Recommended single-entity update loop (for multi-entity updates, prefer [Batch `Update()`](#batch-update) below):
```C++
for (int entityID = 0; entityID < updatePointsNo; ++entityID)
  if (tree.Update(entityID, workingPoints[entityID], updatePoints[entityID], workingPoints))
    workingPoints[entityID] = updatePoints[entityID];
```

### Batch `Update()`

`DynamicHashOrthoTreeCore` and `OrthoTreeManaged` provide batch `Update()` overloads designed for moving-object and per-frame workloads where multiple entities change at once. Compared to calling single-entity `Update()` in a loop, batch `Update()` avoids per-entity memory churn, keeps stationary entities in place, compacts vacated nodes in a single pass, prunes empty branches, and tightens MBR / root bounds.

#### Supported Input Matrix

| Layer | Strategy | Accepted Input Forms |
| :--- | :--- | :--- |
| **`Core`** | `ContiguousIndex` / `StableIndex` | Contiguous range of `Geometry` / `Entity` (`span`, `vector`, `std::array`); sparse range of `[EntityID, Geometry]` pairs, 2-tuples, or 2-field structured-bindable structs (`vector<pair>`, `vector<tuple>`, `vector<MyChangeReport>`, `std::array<MyChangeReport, N>`, `unordered_map`, `map`, views); range of `EntityID`s + mutated `entities` (`vector<EntityID>`, `std::array<EntityID, N>`, `unordered_set<EntityID>`, views). |
| **`Core`** | `EntityKeyed` | Any `input_range` of `Entity` (`unordered_map`, `map`, `vector<Entity>`, views); sparse range of `[EntityID, Geometry]` pairs, 2-tuples, or 2-field structured-bindable structs; range of `EntityID`s + mutated `entities`. |
| **`Managed`** | `ContiguousIndex` / `StableIndex` | Contiguous range of `Entity` (`span`, `vector`, `std::array`, lvalue or rvalue move); sparse range of `[EntityID, Entity]` pairs, 2-tuples, or 2-field structured-bindable structs (`vector<pair>`, `vector<tuple>`, `vector<MyChangeReport>`, `std::array<...>`, `unordered_map`, `map`, views, single-pass `input_range`). |
| **`Managed`** | `EntityKeyed` | Any `input_range` of `Entity` or convertible-to-`Entity` items (`unordered_map`, `map`, `vector<pair>`, `std::array<...>`, views, single-pass `input_range`, lvalue or rvalue move). |

#### Return Type (`UpdateResult`)

All batch `Update()` overloads return `DynamicHashOrthoTreeCore::UpdateResult`:
* `result.failedEntities`: `std::unordered_set<EntityID, typename EA::Hash>` containing every `EntityID` that failed to update.
* `result.IsSuccess()` / `explicit operator bool()`: returns `true` iff `failedEntities.empty()`, enabling concise checks like `if (tree.Update(updates, points))`.

<details><summary>Core (`DynamicHashOrthoTreeCore`) — All Accepted Input Forms</summary>

```cpp
// 1. Sparse [EntityID, Geometry] pairs (existingEntities still holds old geometries)
std::vector<std::pair<index_t, Point3D>> pairUpdates = {
  { 0, { 8.5, 8.5, 8.5 } },
  { 4, { 1.5, 1.5, 1.5 } },
};
auto res1 = tree.Update(pairUpdates, workingPoints, PAR_EXEC);
for (auto const& [id, pt] : pairUpdates)
  if (!res1.failedEntities.contains(id))
    workingPoints[id] = pt;

// 2. Sparse 2-element tuples, custom 2-field structured-bindable structs, or associative maps
std::vector<std::tuple<index_t, Point3D>> tupleUpdates = {
  { 1, { 2.0, 3.0, 4.0 } },
};
auto res2 = tree.Update(tupleUpdates, workingPoints);

struct MyChangeReport { index_t id; Point3D newPos; };
std::vector<MyChangeReport> structUpdates = {
  { 0, { 3.5, 3.5, 3.5 } },
};
tree.Update(structUpdates, workingPoints);

std::unordered_map<index_t, Point3D> mapUpdates = {
  { 2, { 5.0, 6.0, 7.0 } },
};
auto res3 = tree.Update(mapUpdates, workingPoints);

// 3. Full contiguous replacement (non-keyed; index i updates EntityID(i), zero-copy direct indexing)
// Works with std::span, std::vector, and std::array<Geometry, N>:
if (auto res4 = tree.Update(std::span<Point3D const>(nextPoints), workingPoints, PAR_EXEC))
  workingPoints = nextPoints;

std::array<Point3D, 2> arrayUpdates = { Point3D{ 6.0, 6.0, 6.0 }, Point3D{ 4.0, 4.0, 4.0 } };
tree.Update(arrayUpdates, workingPoints);

// 4. Full in-place sync (pass already-mutated container as both arguments)
tree.Update(workingPoints, workingPoints, PAR_EXEC);

// 5. EntityID range + already-mutated `entities` (zero geometry copies)
workingPoints[1] = { 9.2, 1.2, 1.2 };
workingPoints[5] = { 0.8, 9.2, 9.2 };
std::vector<index_t> changedIDs = { 1, 5 };
auto res5 = tree.Update(changedIDs, workingPoints, PAR_EXEC);

// Also accepts non-contiguous ID containers or lazy views:
std::unordered_set<index_t> dirtyIdSet = { 1, 5 };
tree.Update(dirtyIdSet, workingPoints);

// 6. EntityKeyed trees (e.g., OctreePointMap): map, pair vector, or lazy std::ranges view
std::unordered_map<index_t, Point3D> keyedUpdates = {
  { 10, { 3.0, 3.0, 3.0 } },
  { 20, { 7.0, 7.0, 7.0 } },
};
auto res6 = keyedTree.Update(keyedUpdates, entityMap, PAR_EXEC);

auto activeOnly = pairUpdates | std::views::filter([](auto const& p) { return p.first != 0; });
keyedTree.Update(activeOnly, entityMap);
```

</details>

<details><summary>Managed (`OrthoTreeManaged`) — All Accepted Input Forms</summary>

`OrthoTreeManaged::Update()` automatically commits only succeeded updates into `m_entities` and leaves failed/missing entries untouched in both `m_tree` and `m_entities`.

```cpp
// 1. Indexed sparse [EntityID, Entity] pairs, tuples, or maps
std::vector<std::pair<index_t, Point3D>> sparsePairs = {
  { 0, { 7.0, 7.0, 7.0 } },
  { 2, { 1.5, 1.5, 1.5 } },
};
if (auto res = managedTree.Update(sparsePairs, PAR_EXEC); !res) {
  // inspect res.failedEntities
}

std::unordered_map<index_t, Point3D> sparseMap = { { 1, { 4.0, 4.0, 4.0 } } };
managedTree.Update(sparseMap);

std::vector<std::tuple<index_t, Point3D>> sparseTuples = { { 1, { 4.5, 4.5, 4.5 } } };
managedTree.Update(sparseTuples);

struct MyChangeReport { index_t id; Point3D newPos; };
std::vector<MyChangeReport> sparseStructs = { { 1, { 5.0, 5.0, 5.0 } } };
managedTree.Update(sparseStructs);

// 2. Indexed full contiguous range (updates indices 0..size-1; indices >= m_entities.size() fail)
// Works with std::span, std::vector, and std::array<Entity, N>:
std::vector<Point3D> fullNext = /* ... */;
managedTree.Update(std::span<Point3D const>(fullNext), PAR_EXEC);
managedTree.Update(std::move(fullNext), PAR_EXEC); // moves elements into m_entities

std::array<Point3D, 2> fixedNext = { Point3D{ 1.0, 1.0, 1.0 }, Point3D{ 2.0, 2.0, 2.0 } };
managedTree.Update(fixedNext);

// 3. EntityKeyed ranges (map, pair vector, rvalue move, or custom keyed Entity)
std::unordered_map<index_t, Point3D> keyedMap = {
  { 10, { 9.0, 1.0, 1.0 } },
  { 20, { 2.0, 8.0, 2.0 } },
};
managedMapTree.Update(std::move(keyedMap), PAR_EXEC);

std::vector<std::pair<index_t, Point3D>> keyedVec = { { 10, { 1.5, 1.5, 1.5 } } };
managedMapTree.Update(keyedVec);

// 4. Lazy / non-sized C++20 views and single-pass input ranges
auto filtered = keyedVec | std::views::filter([](auto const& p) { return p.first == 10; });
managedMapTree.Update(filtered);
```

</details>

#### Quirks, Guarantees & Nuances

* **Best-effort per entity (all `EntityIdStrategy` modes)**: Unlike bulk `Insert()` (which is all-or-nothing on non-keyed containers), batch `Update()` applies every valid entry even if other entries fail (unknown `EntityID`, erased `StableIndex` hole, or out-of-space geometry when `ALLOW_OUT_OF_SPACE_INSERTION == false`). Failed IDs are left in their original nodes and returned in `result.failedEntities` (with `static_cast<bool>(result) == false`).
* **Duplicate `EntityID`s follow last-write-wins**: If the same `EntityID` appears multiple times in one batch, only the final occurrence takes effect. If the final occurrence fails (e.g., out-of-space), the entity remains at its original position even if an earlier entry was valid; conversely, a later valid entry overrides an earlier out-of-space entry.
* **Same-node fast path & split-node descent**: Entities whose new geometry remains inside their current leaf stay in place with zero `MemoryResource` or node-map churn. Entities currently in a split internal node whose new geometry now fits deeper (for example, a shrunken AABB) are treated as moved so they descend into child nodes for tighter query pruning.
* **MBR tightening & root-box refresh**: Unlike single-entity `Update()` / `Erase()`, batch `Update()` recomputes and tightens `NodeGeometryStorage::MBR` bounds bottom-up across all affected nodes and their ancestors, preventing monotonic MBR bloat across repeated frames. When `ALLOW_OUT_OF_SPACE_INSERTION == true` with `NodeGeometryStorage::None` or `MinPoint`, the root bounding box both expands when entities leave nominal space and tightens back when they return.
* **`USE_REVERSE_MAPPING == false` behavior**: Resolves old node locations in a single `O(N)` scan over `m_nodes` for the whole batch (instead of `O(K * N)`). Enable `USE_REVERSE_MAPPING = true` (default in `PointConfiguration` / `BoxConfiguration`) for `O(1)` per-entity lookup.
* **Re-insertion & balance**: Moved entities are batch-removed (one compaction pass per source node + bottom-up pruning of empty branches) and re-inserted via the bulk radix-partition/cluster-emit pipeline with existing-tree-aware leaf/child routing (so small batches do not pollute the root or split internal nodes). There is no `InsertionMode` parameter, and existing overflowing leaves are not recursively rebalanced.
* **Parallelism**: Pass `PAR_EXEC` (`ExecutionTags::Parallel`) to parallelize old-node lookup and stationary/moved classification when `<execution>` is supported (falls back to sequential otherwise).

> [!WARNING]
> **ID-range overload + `ALLOW_OUT_OF_SPACE_INSERTION == false` + `NodeGeometryStorage::MBR`**: Because `Update(updatedEntityIDs, entities)` reads geometries from an already-mutated `entities` container, if an entity fails out-of-space validation while a sibling in the *same* node moves and triggers MBR recomputation, that node's MBR will be computed using the failed entity's mutated geometry. When you need atomic rollback with exact MBRs on out-of-space rejection, use the sparse `[EntityID, Geometry]` overload (mutating `existingEntities` only for succeeded IDs) or `OrthoTreeManaged::Update()`.

## Querying

### Entity testers
During query operations, the structural layout of the tree only knows about bounding geometries (AABBs or points).
This is usually only enough for prefiltering, to reduce the number of the precise geometry tests. Also, often, you need to filter search results based on user-defined attributes or custom entity metadata (e.g., checking if an entity's physical material matches, or if a flag is active). 

OrthoTree supports various tester signatures for different query types:
* **Basic Filter**: `bool(EntityID)` or `bool(Entity)`
* **Raycasting**: `bool(EntityID, TVector rayOrigin, TVector rayDir)` or `std::optional<TScalar>(...)` for custom hit distance.
* **Plane/Frustum**: `bool(EntityID, TPlane)`
* **Range**: `bool(EntityID, TBox)`

To accomplish this, you can provide an **Entity Tester** (e.g., a lambda) passed to the query function that acts as a custom filter.

```cpp
auto activeEntities = managedTree.RangeSearch(searchBox, RangeSearchMode::Inside, GA::BASE_TOLERANCE, [&](EntityID id) {
  return storedEntities[id].isActive; // only include active entities
});
```

### Query types
OrthoTree implements several ready-made, highly-optimized spatial queries out-of-the-box:
* **Range Search**: `RangeSearch(range, ...)` Finds entities that overlap or are entirely within a bounding box.
* **Collision Detection**: `CollisionDetection(...)` Retrieves pairs of entities whose geometrical boundaries intersect.
* **KNN**: `GetNearestNeighbors(point, k, ...)` Finds the k-closest entities to a given point. For boxes, it considers optimistic and pessimistic distances, which could result in more than k entities that surely contain the real k-closest entities after precise tests.
* **Pick Search**: `PickSearch(point, ...)` Finds entities containing a given point.
* **Raycasting**: `RayIntersectedAll(ray, ...)` or `RayIntersectedFirst(ray, ...)` finds intersections along a ray within a conical tolerance.
* **Plane Search**: `PlaneSearch(plane, ...)` Finds entities intersected by a hyperplane.
* **Frustum Culling**: `FrustumCulling(planes, ...)` Finds entities within or intersected by a set of boundary planes.

### `Query()`
The generic `Query` interface allows for complex, multi-condition searches. You can combine multiple search criteria (Range, Frustum, Custom Testers) using logical AND or OR.

```cpp
auto conditions = std::vector<OctreeBox::QueryCondition>{
  OctreeBox::ByWithin(boundingBox),
  OctreeBox::BySatisfies([](EntityID id) { return id % 2 == 0; })
};
// Combined with logical AND by default
auto results = tree.Query(conditions, entities); 

// alternative:
auto results = tree.Query(std::array{
  OctreeBox::ByWithin(boundingBox1),
  OctreeBox::ByOverlaps(boundingBox2),
  OctreeBox::ByInFrustum(frustumPlanesWithAllowedHitFlags),
  OctreeBox::BySatisfies([](Entity const& entity) { return entity.isActive; }),
  OctreeBox::BySatisfies([](EntityID id) { return id % 2 == 0; })
}, entities); 

// Combined with logical Or
auto resultsOr = tree.Query<LogicalOperator::Or>(conditions, entities); 
```

### Traversals
For advanced users needing direct access to the tree structure, several traversal methods are provided:
* **Depth-First**: `TraverseEntitiesDepthFirst(procedure)` or `GetEntitiesDepthFirst()`
* **Breadth-First**: `TraverseEntitiesBreadthFirst(procedure)` or `GetEntitiesBreadthFirst()`
* **Priority-Based**: `TraverseEntitiesByPriority(procedure, priorityCalculator)` useful for distance-ordered processing.

For `TraverseEntitiesByPriority`, the `priorityCalculator` receives a `TBox const& nodeBox` and must return a priority value (any comparable type). Wrap it in `std::optional<TPriority>` to **skip** a subtree entirely when returning `std::nullopt`.

All traversal `procedure` callbacks must return a `TraverseControl` value to guide the traversal:
* `TraverseControl::Continue` — proceed normally into children.
* `TraverseControl::SkipChildren` — visit this node but do not descend into its children.
* `TraverseControl::Terminate` — stop the entire traversal immediately.

```cpp
tree.TraverseEntitiesByPriority(
  [&](auto const& entitiesInNode, TBox const& nodeBox, float priority) {
    for (auto id : entitiesInNode)
      process(id);
    return TraverseControl::Continue;
  },
  [&](TBox const& nodeBox) -> std::optional<float> {
    float dist = distanceTo(nodeBox);
    if (dist > maxRange)
      return std::nullopt; // skip this entire subtree
    return dist;
  });
```

## Serialization

OrthoTree provides a flexible, non-intrusive serialization architecture designed for easy integration with existing C++ serialization libraries like **Cereal** and **Boost.Serialization**, while also providing lightweight built-in archives for common formats. 
* The `orthotree/serialization.h` header provides the non-intrusive serialization functions for all OrthoTree types.
* The `orthotree/serialization/*_archive.h` files are built-in archives for binary/MsgPack.
* Your types can be serialized by providing a member `serialize` function or a non-intrusive standalone function. See [Serializing Your Custom Types](#serializing-your-custom-types) for more information.

### Integration with Third-Party Libraries

The library's core structures (Octree, BVH, Managed containers) and all geometric types (Point, Box, Ray, Plane) are ready to be serialized using any library that supports the `archive & object` or `archive(object)` pattern.

#### Cereal & Boost.Serialization
OrthoTree automatically detects if **Cereal** or **Boost.Serialization** headers are included before its own headers. If found, it enables specialized bridges to ensure Named Value Pairs (NVPs) and versioning work seamlessly with these libraries.

<details><summary>Cereal Integration Example</summary>

```cpp
#include <cereal/archives/binary.hpp>
#include <cereal/archives/json.hpp>
#include <cereal/types/vector.hpp>
#include <orthotree/octree.h>
#include <orthotree/serialization.h> // Include this for serialization support

// Saving
{
  std::ofstream os("tree.json");
  cereal::JSONOutputArchive archive(os);
  archive(cereal::make_nvp("myTree", managedTree));
}

// Loading
{
  std::ifstream is("tree.json");
  cereal::JSONInputArchive archive(is);
  archive(cereal::make_nvp("myTree", managedTree));
}
```
</details>

### Built-in Archives

For projects that want to avoid additional dependencies, OrthoTree includes lightweight, header-only archives in the `orthotree/serialization/` directory.

* **Binary** (`binary_archive.h`): Compact binary format with endianness support. Recommended for production persistence. Supports full **Round-Trip** (Read/Write).
* **MsgPack** (`msgpack_archive.h`): Compact binary format compatible with the MessagePack specification (requires `msgpack-cxx`).

<details><summary>Built-in Binary Archive Example (Read/Write)</summary>

```cpp
#include <orthotree/octree.h>
#include <orthotree/serialization.h>
#include <orthotree/serialization/binary_archive.h>

#include <fstream>

using namespace OrthoTree;

// Save
{
  std::fstream fs("data.bin", std::ios::out | std::ios::binary);
  BinaryOutputArchive ar(fs);
  ar & make_nvp("tree", tree);
}

// Load
{
  std::fstream fs("data.bin", std::ios::in | std::ios::binary);
  BinaryInputArchive ar(fs);
  ar & make_nvp("tree", tree);
}
```
</details>

### Serialization for built-in adapters

For built-in adapters, the serialization functions are provided in the `orthotree/serialization/adapters/` directory. You need to include the corresponding adapter header file to enable the serialization functions for the adapter.

<details><summary>Eigen Adapter Example</summary>

```cpp
#include "orthotree/octree.h"
#include "orthotree/serialization.h"
#include "orthotree/serialization/binary_archive.h"
#include "orthotree/serialization/adapters/eigen.h"

void example() {
    Eigen::OctreePointM3d tree(
      Eigen::AlignedBox3d(Eigen::Vector3d(0.0, 0.0, 0.0), Eigen::Vector3d(1.0, 1.0, 1.0)),
      3);
    tree.Add(Eigen::Vector3d{ 0.1, 0.1, 0.1 });
    tree.Add(Eigen::Vector3d{ 0.9, 0.9, 0.9 });

    std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
    {
      OrthoTree::BinaryOutputArchive ar_out(ss);
      ar_out& make_nvp("tree", tree);
    }

    ss.seekg(0);
    Eigen::OctreePointM3d tree_load;
    {
      OrthoTree::BinaryInputArchive ar_in(ss);
      ar_in& make_nvp("tree", tree_load);
    }
}
```
</details>

### Implementing Your Own Archive

* `is_loading()` / `is_saving()` methods (or member types like `using is_loading = std::true_type`).
* `operator&` for primitive types and NVPs.
* `operator&` for `SizeTag` (required for collections/arrays).

<details><summary>Custom Archive Interface</summary>

```cpp
class MyCustomArchive {
public:
  // Both method and type-alias (std::true_type) styles are supported
  bool is_loading() const { return false; }
  using is_saving = std::true_type; 

  // Primitive types
  template<typename T>
  MyCustomArchive& operator&(T& val) {
    if constexpr (std::is_arithmetic_v<T>) { /* ... */ }
    return *this;
  }

  // Named Value Pairs
  template<typename T>
  MyCustomArchive& operator&(NameValuePair<T> nvp) {
    return (*this & nvp.value);
  }

  // Size Tags (required for arrays/collections)
  template<typename T>
  MyCustomArchive& operator&(SizeTag<T> tag) {
    return (*this & tag.value);
  }
};
```
</details>

### Serializing Your Custom Types

To make your own types serializable by OrthoTree's built-in archives (or integrated third-party libraries), you can provide either a member `serialize` function or a non-intrusive standalone function. 

For text output (e.g., JSON, XML, YAML), the library provides the following metadata:
* **Named Value Pairs (NVP)**: Used to identify members.
* **Size Tags**: Used for sequence validation and boundary checks.

<details><summary>Intrusive Member Function Example</summary>

```cpp
struct MyEntity {
  int id;
  float data;

  template<typename TArchive>
  void serialize(TArchive& ar) {
    ar & make_nvp("id", id);
    ar & make_nvp("data", data);
  }
};
```
</details>

<details><summary>Non-Intrusive Standalone Function Example</summary>

```cpp
namespace MyNamespace {
  struct MyPoint { float x, y; };

  template<typename TArchive>
  void serialize(TArchive& ar, MyPoint& pt) {
    ar & make_nvp("x", pt.x);
    ar & make_nvp("y", pt.y);
  }
}
```
*Note: Standalone functions should be placed in the same namespace as the type or in the `OrthoTree` namespace to be found via ADL.*
</details>

<details><summary>Non-Default Constructible Types</summary>

If your type does not have a default constructor, you must specialize the `OrthoTree::load_construct` template. This factory-like mechanism allows you to handle manual instantiation during the load process.

```cpp
struct RigidPoint {
  float x, y;
  RigidPoint(float x, float y) : x(x), y(y) {} // No default constructor
};

namespace OrthoTree {
  template<typename TArchive>
  struct load_construct<TArchive, RigidPoint> {
    static RigidPoint load(TArchive& ar) {
      float x, y;
      ar & make_nvp("x", x);
      ar & make_nvp("y", y);
      return RigidPoint(x, y);
    }
  };
}
```
</details>

### Error Handling & Versioning

OrthoTree follows the established pattern of delegating error handling (such as data corruption, version mismatch, or structural inconsistencies) to the archive library. 

#### Versioning Policy
Data integrity and backward compatibility are managed through the internal `SERIALIZED_VERSION_ID` for each complex type. 
* **Standard Updates**: While we strive for full backward compatibility, version changes that are handled internally may only result in a patch version (3rd digit) increment of the library.
* **Breaking Changes**: In cases of major architectural refactoring where maintaining compatibility is not feasible within reasonable effort, the `SERIALIZED_VERSION_ID` will be incremented. Such breaking changes will be documented in the [CHANGELOG](../CHANGELOG.md) and will trigger a **Minor version** increment in the release tag.

#### Error Handling
The error reporting strategy depends on the archive implementation:
* **Cereal / Boost.Serialization / MsgPack**: These libraries typically use and report errors by throwing **Exceptions** (e.g., `cereal::Exception`). When using these integration points, **client code must be prepared to handle exceptions** during load and save operations.
* **Built-in Binary Archive**: `BinaryInputArchive` / `BinaryOutputArchive` check the underlying `std::iostream` state on reads/writes and throw `std::runtime_error` on stream failure, version mismatch, or invalid/out-of-bounds deserialized data (as do the serialization helpers in `serialization.h`). Client code loading untrusted or potentially failing streams should handle `std::runtime_error` (and check stream state as appropriate).

> [!TIP]
> When using third-party archives, you can use their native versioning features (e.g., `CEREAL_CLASS_VERSION`) or rely on OrthoTree's internal versioning preserved within the archive.
