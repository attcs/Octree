# Octree/Quadtree/N-dimensional linear tree
[![Build and Test](https://github.com/attcs/Octree/actions/workflows/build_and_test.yml/badge.svg)](https://github.com/attcs/Octree/actions/workflows/build_and_test.yml)
<br>
Lightweight, parallelizable C++ implementation of an Octree/Quadtree/N-d orthotree using Morton Z curve-based location code ordering.<br>
<br>
What is an octree and what is it good for? https://en.wikipedia.org/wiki/Octree <br>
What is the Morton-Z space-filling curve? https://en.wikipedia.org/wiki/Z-order_curve <br>
What is a Loose Octree? https://anteru.net/blog/2008/loose-octrees/

[CHANGELOG](./CHANGELOG.md) | [DOCUMENTATION](./docs/README.md) | [ARCHITECTURE](./docs/ARCHITECTURE.md) | [BENCHMARKS](https://attcs.github.io/Octree/dev/docs/benchmark_viewer.html)

## Features
* Adaptable to any existing geometric system
* Adaptable to the original container of geometrical entities
* Arbitrary number of dimensions for other scientific usages
* Differentiated Static and Dynamic solution
* Optionally Loose octree
* Static BVH tree
* Serialization support (Built-in binary archives, MsgPack archiver, compatible with Boost and Cereal)
* Parallelization is available (via `std::execution` policies)
* Edit functions to Insert/Update/Erase entities
* Wide range of search functions for both AABBs and points
  * Range search
  * Pick search
  * K - Nearest neighbor search
  * Ray-traced search
  * Plane intersection
  * Frustum culling
* Collision detection
* Additional entity testers for the search functions
* Nodes can be accessed in O(1) time
* Search is accelerated by Morton Z curve based location code
* Both the non-owning `Core` and the `Managed` wrappers are provided

## Limitations
* Maximum number of dimensions is 63.
* Maximum depth of octree solutions is 21.

## Requirements
* Language standard: C++20 or above
* Parallel execution via the `PAR_EXEC` tag requires support for `std::execution` policies (usually requiring TBB on Linux and macOS).

## Installation

### CMake (FetchContent)
You can include OrthoTree in your project using CMake's FetchContent:

```cmake
include(FetchContent)
FetchContent_Declare(
  OrthoTree
  GIT_REPOSITORY https://github.com/attcs/Octree.git
  GIT_TAG v3.5.0 # Or use a specific commit hash
)
FetchContent_MakeAvailable(OrthoTree)

target_link_libraries(your_project PRIVATE OrthoTree::OrthoTree)
```

### CPM
Or using [CPM.cmake](https://github.com/cpm-cmake/CPM.cmake):

```cmake
CPMAddPackage(
  NAME OrthoTree
  GITHUB_REPOSITORY attcs/Octree
  GIT_TAG v3.5.0
)

target_link_libraries(your_project PRIVATE OrthoTree::OrthoTree)
```

### Single-Header Integration (Recommended for Quick Starts)
Alternatively, you can use the single-header version of OrthoTree (`orthotree.h`) located in [single_include/orthotree.h](./single_include/orthotree.h). 

Simply download it, drop it into your project folder, and include it:
```cpp
#include "orthotree.h"
```

To automatically enable third-party adapters (like Eigen, GLM, CGAL, Boost) or serialization (MsgPack), include their headers *before* including `orthotree.h`, or define the corresponding support macro:
- **Eigen**: `#define ORTHOTREE_EIGEN_SUPPORT` (or include `<Eigen/Geometry>` before `orthotree.h`)
- **GLM**: `#define ORTHOTREE_GLM_SUPPORT` (or include `<glm/glm.hpp>` before `orthotree.h`)
- **Boost**: `#define ORTHOTREE_BOOST_SUPPORT` (or include `<boost/geometry.hpp>` before `orthotree.h`)
- **CGAL**: `#define ORTHOTREE_CGAL_SUPPORT` (or include CGAL headers before `orthotree.h`)
- **MsgPack**: `#define ORTHOTREE_SERIALIZATION_MSGPACK_SUPPORT` (or include `<msgpack.hpp>` before `orthotree.h`)
- **Unreal**: `#define ORTHOTREE_UNREAL_SUPPORT`
- **UNIGINE**: `#define ORTHOTREE_UNIGINE_SUPPORT`

To regenerate the single-header from the modular source files:
- Run the Python script: `python scripts/amalgamate.py`
- Or use the CMake target if configured: `cmake --build build --target generate_single_header`

### Manual Installation
Since it's a header-only library, you can also just download the `include` folder and add it to your project's include paths. 

Alternatively, use the provided CMake install target:
```bash
cmake -B build
cmake --install build --prefix /your/install/path
```

### Building tests and benchmarks

Build and run the unit and adapter test suites:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DORTHOTREE_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

To also build benchmarks (requires the Google Benchmark submodule via `git submodule update --init`):
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DORTHOTREE_BUILD_TESTS=ON -DORTHOTREE_BUILD_BENCHMARKS=ON
cmake --build build --parallel
```
* `ORTHOTREE_BUILD_TESTS`: `orthotree_unittests` and `orthotree_adaptortests` (GoogleTest; the MSVC CppUnitTest sources run through [a compatibility header](./tests/unittests/gtest_compat/CppUnitTest.h)).
* `ORTHOTREE_BUILD_BENCHMARKS`: `orthotree_benchmarks` (Google Benchmark submodule: `git submodule update --init`) and `orthotree_benchmarks_manual`.
* Installed dependencies of any version are used first (`find_package()`, e.g. vcpkg, Homebrew, distro packages). With `ORTHOTREE_FETCH_DEPENDENCIES=ON` (default) missing GoogleTest, Eigen and glm are downloaded with [CPM.cmake](./cmake/CPM.cmake). Boost and CGAL must be installed externally; without them the tests needing them are skipped with a warning.
* `ORTHOTREE_BENCHMARK_NATIVE_OPTIMIZATIONS=OFF` disables `-O3 -march=native` (MSVC: `/O2 /arch:AVX2`) for portable benchmark binaries.
* Tests need CMake 3.18 or newer; benchmarks build with CMake 3.14.

## Usage
* Use `BaseGeometryAdapterConcept` or `GeometryAdapterConcept` to adapt the actual geometric system. It is not a necessary step, basic point/vector and bounding box objects are available.
* Decide whether to let the octree manage the geometry or not. `Managed` types handle the geometry life-cycle, while unmanaged types only update relevant metadata about changes.
* Use `PAR_EXEC` tag as first parameter of constructor for parallel execution
* Use `PickSearch()` / `RangeSearch()` member functions to collect the wanted IDs
* Use `PlaneSearch()` / `PlaneIntersection()` / `PlanePositiveSegmentation()` member functions for hyperplane related searches
* Use `FrustumCulling()` to get entities in the multi-plane-bounded space/frustum
* Use `Core` edit functions `Insert()`, `Update()`, `UpdateIndexes()`, `Erase()` if some of the underlying geometrical elements were changed or reordered
* Use `InsertUnique()` if tolerance-based unique insertion is needed for points
* Use `Insert()` to split overflowing nodes during entity insertion
* Use `Managed` edit functions `Add()`, `Update()`, `Erase()` if one of the underlying geometrical elements is changed 
* Use `CollisionDetection()` member function for bounding box overlap examination.
* Use `TraverseEntitiesBreadthFirst()` / `TraverseEntitiesDepthFirst()` / `TraverseEntitiesByPriority()` to traverse the tree from up to down with user-defined `procedure()`.
* Use `GetNearestNeighbors()` for kNN search. https://en.wikipedia.org/wiki/K-nearest_neighbors_algorithm
* Use `RayIntersectedFirst()` or `RayIntersectedAll()` to get intersected bounding boxes in order by a ray.

## Notes
* Header only implementation.
* Point and Bounding box-based solutions are distinguished.
* Core types store only the entity ids; use Managed types to manage both the tree and the original entity data.
* Naming
  * Managed types have "M" postfix (e.g., `OctreeBoxM`).
  * Aliases named with "Map" are declared for `std::unordered_map` geometry containers (e.g., `QuadtreeBoxMap`, `OctreeBoxMap`, `OctreeBoxMapM`). Non-"Map" aliases use `std::span`, which is compatible with `std::vector`, `std::array`, or any contiguous container.
  * `s` means adjustable `LOOSE_TREE` for box-types (e.g., `OctreeBoxMs`).
* For box types 2.0 loose tree is the default.
* Original geometry data is not stored in Core types, so any search function needs them as an input.
* Tested compilers: MSVC 2022, Clang 12.0.0, GCC 11.3, AppleClang 16.0.0

## Attached adapters
* Default: 2D, 3D...63D; `std::array` based structures (`PointND`, `VectorND`, `BoundingBoxND`, `RayND`, `PlaneND`)
* CGAL: 2D, 3D; `CGAL::OctreePoint`, `OctreeBox`, `OctreePointM`, `OctreeBoxM`, etc. (`adapters/cgal.h`)
* Eigen: 2D, 3D; `Eigen::OctreePoint3d`, `OctreePointM3d`, `OctreeBox3d`, `OctreeBoxM3d`, etc. (`adapters/eigen.h`)
* glm: 2D, 3D, 4D; `glm::octree_point`, `octree_box`, `octree_point_m`, `octree_box_m`, etc. (`adapters/glm.h`)
* Unreal Engine: 2D, 3D; `FOctreePoint`, `FOctreePointM`, `FOctreeBox`, `FOctreeBoxM`, etc. (`adapters/unreal.h`)
* UNIGINE Engine: 2D, 3D; `Unigine::Math::OctreePoint`, `OctreePointM`, `OctreeBox`, `OctreeBoxM`, `WorldOctreePoint`, `WorldOctreeBoxM`, etc. (`adapters/unigine.h`)
* Boost: 2D, 3D; `boost::geometry::octree_point`, `octree_box`, etc. (`adapters/boost.h`)
* `struct{x,y,z}`: 2D, 3D; (`adapters/xyz.h`)

## Which Tree Should I Pick?

| Need | Recommended Type | Notes |
| :--- | :--- | :--- |
| **Frequent `Add` / `Update` / `Erase`** | Dynamic Octree (`OctreePointM`, `OctreeBoxM`) | Hash-based mutable tree; supports O(1) updates via reverse mapping or known old geometry. |
| **Build once, fast range / kNN / spatial queries** | Static Octree (`StaticOctreePointM`, `StaticOctreeBoxM`) | Contiguous linear memory layout, minimal footprint, high cache coherency. |
| **Build once, heavy raycasting or non-uniform scenes** | Static BVH (`StaticBVHBox3DM`, `StaticBVHPoint3DM`) | Binned SAH linear BVH (`#include "orthotree/bvh.h"`); adapts to skewed/clustered geometry. |
| **Dynamic scene of rigid meshes (TLAS–BLAS)** | Dynamic Octree (TLAS) + Static BVH / Static Octree (BLAS) | Use `OctreeBox` as a top-level structure for moving instances, and `StaticBVHBox3D` (or `StaticOctreeBox`) per mesh in local space. |
| **Library owns your entities (simplest & safest)** | **Managed** (`*M` suffix, e.g. `OctreeBoxM`) | Keeps entity container and tree in sync automatically. |
| **You already own `std::vector<MyObject>`** | **Core** (no `M` suffix, e.g. `OctreeBox`) | Stores only `EntityID`s; see [Quick Recipe: Adapt `std::vector<MyObject>`](./docs/README.md#quick-recipe-adapt-your-own-stdvectormyobject). |
| **Sparse / arbitrary integer or custom IDs** | **Map** (`*Map` / `*MapM`, e.g. `OctreeBoxMapM`) | Uses `std::unordered_map`-style keyed storage (`EntityIdStrategy::EntityKeyed`). |
| **Overlapping AABBs of varying sizes** | **Loose** box tree (default: `LOOSE_FACTOR = 2.0` + `MBR`) | Prevents boxes straddling split planes from piling up in the root. |

## Major aliases in OrthoTree
* `Core` `OrthoTree` types
  * Static: 
    * Contiguous: `StaticQuadtreePoint`, `StaticOctreePoint`, `StaticOrthoTreePointND<dim, ...>`, `StaticQuadtreeBox`, `StaticOctreeBox`, `StaticOrthoTreeBoxND<dim, ...>`
    * Custom keyed: `StaticQuadtreePointMap`, `StaticOctreePointMap`, `StaticQuadtreeBoxMap`, `StaticOctreeBoxMap`
  * Dynamic:
    * Contiguous: `QuadtreePoint`, `OctreePoint`, `OrthoTreePointND<dim, ...>`, `QuadtreeBox`, `OctreeBox`, `OrthoTreeBoxND<dim, ...>`
    * Custom keyed: `QuadtreePointMap`, `OctreePointMap`, `QuadtreeBoxMap`, `OctreeBoxMap`
* `Managed` types:
  * Static:
    * Contiguous: `StaticQuadtreePointM`, `StaticOctreePointM`, `StaticQuadtreeBoxM`,`StaticOctreeBoxM`,  `StaticOrthoTreePointManagedND<dim, ...>`, `StaticOrthoTreeBoxManagedND<dim, ...>`
    * Custom keyed: `StaticQuadtreePointMapM`, `StaticOctreePointMapM`, `StaticQuadtreeBoxMapM`, `StaticOctreeBoxMapM`
  * Dynamic:
    * Contiguous: `QuadtreePointM`, `OctreePointM`, `QuadtreeBoxM`, `OctreeBoxM`, `OrthoTreePointManagedND<dim, ...>`, `OrthoTreeBoxManagedND<dim, ...>`
    * Custom keyed: `QuadtreePointMapM`, `OctreePointMapM`, `QuadtreeBoxMapM`, `OctreeBoxMapM`
* `Core` `BVH` types
  * Static: 
    * Contiguous: `StaticBVHPoint2D`, `StaticBVHPoint3D`, `StaticBVHPointND<dim, ...>`, `StaticBVHBox2D`, `StaticBVHBox3D`, `StaticBVHBoxND<dim, ...>`
    * Custom keyed: `StaticBVHPointMap2D`, `StaticBVHPointMap3D`, `StaticBVHPointND<dim, ..., false>`, `StaticBVHBoxMap2D`, `StaticBVHBoxMap3D`, `StaticBVHBoxND<dim, ..., false>`
* `Managed` types:
  * Static:
    * Contiguous: `StaticBVHPoint2DM`, `StaticBVHPoint3DM`, `StaticBVHPointManagedND<dim, ...>`, `StaticBVHBox2DM`, `StaticBVHBox3DM`, `StaticBVHBoxManagedND<dim, ...>`
    * Custom keyed: `StaticBVHPointMap2DM`, `StaticBVHPointMap3DM`, `StaticBVHPointManagedND<dim, ..., false>`, `StaticBVHBoxMap2DM`, `StaticBVHBoxMap3DM`, `StaticBVHBoxManagedND<dim, ..., false>`

See the full list of the default aliases in [core/ot_aliases.h](./include/orthotree/core/ot_aliases.h) or [core/bvh_aliases.h](./include/orthotree/core/bvh_aliases.h)

## Basic examples

Usage of Managed types (Recommended)
```C++
    #include "orthotree/octree.h"
    using namespace OrthoTree;
    
    // Example #1: Octree for points
    {
      auto constexpr points = std::array{ Point3D{0,0,0}, Point3D{1,1,1}, Point3D{2,2,2} };
      auto const octree = OctreePointM(points, 3 /*max depth*/);

      auto const searchBox = BoundingBox3D{ {0.5, 0.5, 0.5}, {2.5, 2.5, 2.5} };
      auto const pointIDs = octree.RangeSearch(searchBox); //: { 1, 2 }

      auto neighborNo = 2;
      auto pointIDsByKNN = octree.GetNearestNeighbors(Point3D{ 1.1, 1.1, 1.1 }
        , neighborNo
      ); //: { 1, 2 }
    }
    
    // Example #2: Quadtree for bounding boxes
    {
      auto boxes = std::vector
      {
        BoundingBox2D{ { 0.0, 0.0 }, { 1.0, 1.0 } },
        BoundingBox2D{ { 1.0, 1.0 }, { 2.0, 2.0 } },
        BoundingBox2D{ { 2.0, 2.0 }, { 3.0, 3.0 } },
        BoundingBox2D{ { 3.0, 3.0 }, { 4.0, 4.0 } },
        BoundingBox2D{ { 1.2, 1.2 }, { 2.8, 2.8 } }
      };

      auto quadtree = QuadtreeBoxM(boxes
        , 3            // max depth
        , std::nullopt // user-provided bounding Box for all
        , 1            // max element in a node 
      );

      auto collidingIDPairs = quadtree.CollisionDetection(); //: { {1,4}, {2,4} }

      auto searchBox = BoundingBox2D{ { 1.0, 1.0 }, { 3.1, 3.1 } };

      // Boxes within the range
      auto insideBoxIDs = quadtree.RangeSearch(searchBox); //: { 1, 2, 4 }

      // Overlapping Boxes with the range
      auto overlappingBoxIDs = quadtree.RangeSearch(searchBox, RangeSearchMode::Overlap); 
                               //: { 1, 2, 3, 4 }

      // Picked boxes
      auto pickPoint = Point2D{ 2.5, 2.5 };
      auto pickedIDs = quadtree.PickSearch(pickPoint); //: { 2, 4 }
    }
    
    // Example #3: Parallel creation of octree for bounding boxes
    {
      auto boxes = std::vector
      { 
        BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 1.0, 1.0, 1.0 } } 
        /* and more... */
      };

      auto octreeUsingCtor = OctreeBoxM(PAR_EXEC
        , boxes
        , 3
        , std::nullopt
        , OctreeBox::CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES
      );

      auto octreeUsingCreate = OctreeBoxM::Create<ParExec>(boxes, 3);
    }

    
    // Example #4: Using std::unordered_map-based container
    {
      auto boxes = std::unordered_map<OrthoTree::index_t, BoundingBox2D>{
        { 10, BoundingBox2D{{ 0.0, 0.0 }, { 1.0, 1.0 }}},
        { 13, BoundingBox2D{{ 3.0, 3.0 }, { 4.0, 4.0 }}},
        { 11, BoundingBox2D{{ 1.0, 1.0 }, { 2.0, 2.0 }}},
        { 14, BoundingBox2D{{ 1.2, 1.2 }, { 2.8, 2.8 }}},
        { 12, BoundingBox2D{{ 2.0, 2.0 }, { 3.0, 3.0 }}}
      };

      auto qt = QuadtreeBoxMapM(
        boxes,
        3, // max depth
        std::nullopt, // user-provided bounding Box for all
        1 // max element in a node
      );
    }
    // Example #5: Static BVH + Raycasting & Frustum Culling
    #include "orthotree/bvh.h"
    {
      auto boxes = std::vector{
        BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 1.0, 1.0, 1.0 } },
        BoundingBox3D{ { 2.0, 0.0, 0.0 }, { 3.0, 1.0, 1.0 } },
        BoundingBox3D{ { 5.0, 0.0, 0.0 }, { 6.0, 1.0, 1.0 } }
      };

      auto const bvh = StaticBVHBox3DM(boxes);

      // Raycasting (ray direction should be normalized)
      auto const ray = Ray3D{ .Origin = { -1.0, 0.5, 0.5 }, .Direction = { 1.0, 0.0, 0.0 } };
      auto const firstHit = bvh.RayIntersectedFirst(ray); //: { 0 }
      auto const allHits = bvh.RayIntersectedAll(ray);    //: { 0, 1, 2 } (sorted by distance)

      // Frustum / half-space culling (normals must be normalized; OrigoDistance = dot(Normal, pointOnPlane))
      auto const planes = std::array{
        Plane3D{ .OrigoDistance = 0.0, .Normal = { 1.0, 0.0, 0.0 } },  // x >= 0
        Plane3D{ .OrigoDistance = -4.0, .Normal = { -1.0, 0.0, 0.0 } } // x <= 4
      };
      auto const visibleIDs = bvh.FrustumCulling(planes); //: { 0, 1 }
    }

    // Example #6: Third-party geometry adapter (Eigen)
    #include "orthotree/adapters/eigen.h"
    {
      auto boxes = std::vector{
        Eigen::AlignedBox3f(Eigen::Vector3f(0.0f, 0.0f, 0.0f), Eigen::Vector3f(1.0f, 1.0f, 1.0f)),
        Eigen::AlignedBox3f(Eigen::Vector3f(2.0f, 2.0f, 2.0f), Eigen::Vector3f(3.0f, 3.0f, 3.0f))
      };

      auto const octree = Eigen::OctreeBoxM3f(boxes, 3 /*max depth*/);
      auto const hits = octree.PickSearch(Eigen::Vector3f(0.5f, 0.5f, 0.5f)); //: { 0 }
    }
```

Already have your own `std::vector<MyObject>` or custom math types? See [Adapt to your use-case](./docs/README.md#adapt-to-your-use-case) (including the [15-line `std::vector<MyObject>` recipe](./docs/README.md#quick-recipe-adapt-your-own-stdvectormyobject)).

Usage of Core types
```C++
    #include "orthotree/octree.h"
    using namespace OrthoTree;
    
    // Example #1: Octree for points
    {
      auto constexpr points = std::array{ Point3D{0,0,0}, Point3D{1,1,1}, Point3D{2,2,2} };
      auto const octree = OctreePoint(points, 3 /*max depth*/);

      auto const searchBox = BoundingBox3D{ {0.5, 0.5, 0.5}, {2.5, 2.5, 2.5} };
      auto pointIDsByRange = octree.RangeSearch(searchBox, points); //: { 1, 2 }
      auto pointIDsByKNN = octree.GetNearestNeighbors(Point3D{ 1.1,1.1,1.1 }
        , 2 // k neighbor
        , points
      ); //: { 1, 2 }
    }
    
    // Example #2: Quadtree for bounding boxes
    {
      auto boxes = std::vector
      {
        BoundingBox2D{ { 0.0, 0.0 }, { 1.0, 1.0 } },
        BoundingBox2D{ { 1.0, 1.0 }, { 2.0, 2.0 } },
        BoundingBox2D{ { 2.0, 2.0 }, { 3.0, 3.0 } },
        BoundingBox2D{ { 3.0, 3.0 }, { 4.0, 4.0 } },
        BoundingBox2D{ { 1.2, 1.2 }, { 2.8, 2.8 } }
      };

      auto qt = QuadtreeBox(boxes
        , 3            // max depth
        , std::nullopt // user-provided bounding Box for all
        , 1            // max element in a node 
      );

      auto collidingIDPairs = qt.CollisionDetection(boxes); //: { {1,4}, {2,4} }

      auto searchBox = BoundingBox2D{ { 1.0, 1.0 }, { 3.1, 3.1 } };

      // Boxes within the range
      auto insideBoxIDs = qt.RangeSearch(searchBox, boxes); //: { 1, 2, 4 }

      // Overlapping Boxes with the range
      auto overlappingBoxIDs = qt.RangeSearch(searchBox, boxes, RangeSearchMode::Overlap); //: { 1, 2, 3, 4 }

      // Picked boxes
      auto pickPoint = Point2D{ 2.5, 2.5 };
      auto pickedBoxIDs = qt.PickSearch(pickPoint, boxes); //: { 2, 4 }
    }
```
    
For more examples, see the unit tests. E.g., [example.tests.cpp](./tests/unittests/example.tests.cpp).
<div align="center" width="100%"><img src="./docs/quadtree_example.PNG" align="center" height="300"></div>

## Comparison with alternatives

| Library | Header-only | Dependencies | Dimensions | C++ | License | Adaptability | Key Focus / Features |
| :--- | :---: | :--- | :---: | :---: | :---: | :---: | :--- |
| **OrthoTree**<br>(this) | **✓** | None (STL) | **1D - 63D** <br> (compile-time) | **20** | **MIT** | **High** | CAD / Simulation / Research / Robotics |
| **nanoflann** | **✓** | None (STL) | Full <br> (compile-time) | 11 | BSD | High | Fast KD-trees and k-NN search. |
| **libspatialindex** | ✗ | None | N-D <br> (runtime) | 11 | MIT | Moderate | R*-tree, MVR-tree, TPR-tree, C-API. |
| **madmann91<br>bvh** | **✓** | None (STL) | N-D <br> (compile-time) | 17 | MIT | High | High performance BVH, Ray tracing. |
| **Open3D** | ✗ | Eigen, TBB | 3D only <br> (runtime) | 17 | MIT | ✗ | 3D Point Cloud geometry processing. |
| **Boost.Geometry** | (✓) | Boost | Full <br> (compile-time) | 03 | BSL-1.0 | Moderate | R-trees, heavy header dependency. |
| **CGAL** | ✗ | GMP, MPFR | Full <br> (compile-time) | 14 | GPL/<br>LGPL | Moderate | High precision, complex algorithms. |
| **PCL** | ✗ | Eigen, FLANN | 3D only <br> (runtime) | 14 | BSD | ✗ | 3D Point Cloud processing. |
| **Intel Embree** | ✗ | Binary | 3D only <br> (runtime) | 11 | Apache<br>2.0 | ✗ | Ray Tracing kernels, BVH-centric. |
| **Unreal TOctree** | ✗ | Engine | 3D / 2D <br> (compile-time) | 17 | Proprietary | ✗ | Engine-specific, non-standalone. |

<details>
<summary>Detailed Feature Comparison</summary>

| Feature | **OrthoTree** | nanoflann | spatialindex | madmann/bvh | Open3D | Boost | CGAL | PCL | Embree | Unreal |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **Point support** | **✓** | **✓** | ✓ | ✓ | ✓ | ✓ | ✓ | **✓** | ✗ | ✓ |
| **AABB / Box support** | **✓** | ✗ | ✓ | ✓ | ✓ | ✓ | ✓ | (✓) | **✓** | ✓ |
| **Ray / Raycast** | **✓** | ✗ | ✗ | **✓** | ✓ | (✓) | ✓ | ✗ | **✓** | ✓ |
| **Frustum / Plane queries** | **✓** | ✗ | ✗ | ✗ | ✓ | (✓) | ✓ | ✗ | ✗ | ✗ |
| **kNN search** | **Point, Box** | Point | Point, Box | ✗ | Point | Point, Box | Point, Box | Point | ✗ | ✗ |
| **Collision detection** | **✓** | ✗ | ✗ | ✗ | (✓) | ✓ | ✓ | ✗ | ✗ | ✓ |
| **User-defined traversal** | **✓** | (✓) | ✗ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| **Entity tester predicate for Queries** | **✓** | (✓) | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| **Spatial structures** | **Loose- / Octree / BVH** | KD | R*-Tree / MVR | BVH | Octree / KD | R*-Tree | KD / AABB | Octree / KD | BVH | Loose Octree |
| **Static / Dynamic** | **Both** | Static | Both | Static | Both | Both | Both | Both | Both | Both |
| **Native C API** | ✗ | ✗ | **✓** | ✗ | **✓** | ✗ | ✗ | ✗ | **✓** | ✗ |
| **Serialize** | **✓** | Bin | Bin, Custom | Bin | Bin, JSON | ✗ | (✓) Text/Bin | Bin, Text | ✗ | (✓) Bin |
| **Parallel build** | **✓ (STL)** | ✗ | ✗ | **✓** | ✓ | ✗ | ✓ | ✓ | **✓** | (✓) |
| **GPU acceleration** | ✗ | ✗ | ✗ | ✗ | **✓** | ✗ | ✗ | ✗ | **✓** | **✓** |

</details>
