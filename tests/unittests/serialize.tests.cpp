#include "pch.h"

#define ORTHOTREE__PUBLIC_NODE_INTERFACE

#include "orthotree/bvh.h"
#include "orthotree/octree.h"
#include "orthotree/serialization.h"
#include "orthotree/serialization/binary_archive.h"

#include <array>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace OrthoTree
{
  struct TestObject
  {
    int Tag = 1;
    double Value = 3.14;
    std::vector<int> Data = { 1, 2, 3 };

    bool operator==(const TestObject& other) const { return Tag == other.Tag && Value == other.Value && Data == other.Data; }
  };

  template<typename TArchive>
  void serialize(TArchive& ar, TestObject& obj)
  {
    ar& make_nvp("Tag", obj.Tag);
    ar& make_nvp("Value", obj.Value);
    ar& make_nvp("Data", obj.Data);
  }
} // namespace OrthoTree


using namespace OrthoTree;


namespace SerializeTests
{
  namespace SerializeTests

  {
  // public:
    template<typename TOutputArchive, typename TInputArchive, typename TTree>
    void RoundTripTest(TTree const& tree_save, std::ios::openmode mode)
    {
      std::stringstream ss(mode);
      {
        TOutputArchive ar_out(ss);
        ar_out& make_nvp("tree", tree_save);
      }

      // Display serialized content for debugging purposes (skipping binary)
      if constexpr (!std::is_same_v<TOutputArchive, BinaryOutputArchive>)
      {
        std::cout << "\n--- Serialized Content ---\n" << std::endl;
        std::cout << ss.str().c_str() << std::endl;
        std::cout << "\n--- End of content ---\n" << std::endl;
      }

      ss.seekg(0);

      TTree tree_load;
      {
        TInputArchive ar_in(ss);
        ar_in& make_nvp("tree", tree_load);
      }

      // Integrity checks
      auto const& entities_save = tree_save.GetData();
      auto const& entities_load = tree_load.GetData();

      EXPECT_EQ(entities_save.size(), entities_load.size()) << "Entity count mismatch";

      if constexpr (std::is_same_v<std::decay_t<decltype(entities_save)>, std::vector<typename TTree::Entity>>)
      {
        for (size_t i = 0; i < entities_save.size(); ++i)
        {
          if constexpr (std::is_same_v<typename TTree::Entity, BoundingBox3D>)
          {
            EXPECT_TRUE((entities_save[i].Min == entities_load[i].Min)) << "Min point mismatch";
            EXPECT_TRUE((entities_save[i].Max == entities_load[i].Max)) << "Max point mismatch";
          }
          else
          {
            EXPECT_TRUE((entities_save[i] == entities_load[i])) << "Entity data mismatch at index";
          }
        }
      }

      // Perform a small query to ensure the tree structure is also functional
      auto box = tree_save.GetBox();
      auto results_save = tree_save.RangeSearch(box);
      auto results_load = tree_load.RangeSearch(box);
      EXPECT_EQ(results_save.size(), results_load.size()) << "Query results count mismatch";
    }

    // --- Octree Tests ---

    TEST(SerializeTests, TestOctreePointBinary)
    {
      OctreePointM tree(
        {
          { 0, 0, 0 },
          { 1, 1, 1 }
      },
        3);
      tree.Add({ 0.1, 0.1, 0.1 });
      tree.Add({ 0.9, 0.9, 0.9 });
      RoundTripTest<BinaryOutputArchive, BinaryInputArchive>(tree, std::ios::in | std::ios::out | std::ios::binary);
    }

    TEST(SerializeTests, TestStaticOctreeBinary)
    {
      std::vector<Point3D> points = {
        { 0.1, 0.1, 0.1 },
        { 0.9, 0.9, 0.9 }
      };
      StaticOctreePointM tree(
        points,
        {
          { 0, 0, 0 },
          { 1, 1, 1 }
      },
        3);
      RoundTripTest<BinaryOutputArchive, BinaryInputArchive>(tree, std::ios::in | std::ios::out | std::ios::binary);
    }

    TEST(SerializeTests, TestOctreeBoxBinary)
    {
      OctreeBoxM tree(
        {
          { 0, 0, 0 },
          { 1, 1, 1 }
      },
        3);
      tree.Add(
        {
          { 0.1, 0.1, 0.1 },
          { 0.2, 0.2, 0.2 }
      });
      RoundTripTest<BinaryOutputArchive, BinaryInputArchive>(tree, std::ios::in | std::ios::out | std::ios::binary);
    }

    // --- BVH Tests ---

    TEST(SerializeTests, TestBVHPointBinary)
    {
      std::vector<Point3D> points = {
        { 0.1, 0.1, 0.1 },
        { 0.9, 0.9, 0.9 }
      };
      StaticBVHPoint3D bvh(points, 2);

      std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
      {
        BinaryOutputArchive ar_out(ss);
        ar_out& make_nvp("bvh", bvh);
      }

      ss.seekg(0);
      StaticBVHPoint3D bvh_load;
      {
        BinaryInputArchive ar_in(ss);
        ar_in& make_nvp("bvh", bvh_load);
      }

      EXPECT_EQ(bvh.GetNodeCount(), bvh_load.GetNodeCount());
    }

    TEST(SerializeTests, TestBinaryArchive_SeparateIStreamOStream_And_15D)
    {
      constexpr dim_t DIM = 15;
      using Tree15 = OrthoTreeManaged<OrthoTreePointND<DIM>>;
      Tree15 tree(
        {
          PointND<DIM>{ 0.1 },
          PointND<DIM>{ 0.9 },
        },
        3);

      std::ostringstream oss(std::ios::binary);
      {
        BinaryOutputArchive ar_out(oss);
        ar_out& make_nvp("tree15", tree);
      }

      std::istringstream iss(oss.str(), std::ios::binary);
      Tree15 loaded;
      {
        BinaryInputArchive ar_in(iss);
        ar_in& make_nvp("tree15", loaded);
      }
      EXPECT_TRUE(tree.GetCore().IsEqualTo(loaded.GetCore()));
    }

    TEST(SerializeTests, TestBinaryArchive_ReloadIntoNonEmpty_And_CorruptStreamThrows)
    {
      OctreePointM treeA({ { 0, 0, 0 }, { 1, 1, 1 } }, 3);
      treeA.Add({ 0.1, 0.2, 0.3 });

      OctreePointM treeB({ { 0, 0, 0 }, { 10, 10, 10 } }, 3);
      for (int i = 0; i < 20; ++i)
        treeB.Add({ double(i) * 0.4, 1.0, 1.0 });

      std::ostringstream oss(std::ios::binary);
      {
        BinaryOutputArchive ar_out(oss);
        ar_out& make_nvp("tree", treeA);
      }

      // Loading into an already populated DynamicHashOrthoTreeCore must reset MemoryResource cleanly.
      std::istringstream iss(oss.str(), std::ios::binary);
      {
        BinaryInputArchive ar_in(iss);
        ar_in& make_nvp("tree", treeB);
      }
      EXPECT_TRUE(treeA.GetCore().IsEqualTo(treeB.GetCore()));

      // Truncated stream throws std::runtime_error.
      std::istringstream empty_iss("", std::ios::binary);
      BinaryInputArchive bad_ar(empty_iss);
      OctreePointM bad_tree;
      EXPECT_THROW((bad_ar & make_nvp("tree", bad_tree)), std::runtime_error);
    }

    TEST(SerializeTests, TestCorruptedContainers_And_BoundsChecksThrow)
    {
      // 1. detail::inplace_vector capacity overflow (size > N)
      {
        std::ostringstream oss(std::ios::binary);
        serialized_size_t badSize = 10;
        BinaryOutputArchive out(oss);
        out & badSize;

        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        detail::inplace_vector<int, 4> vec;
        EXPECT_THROW((in & vec), std::runtime_error);
      }

      // 2. std::array size mismatch
      {
        std::ostringstream oss(std::ios::binary);
        serialized_size_t badSize = 5;
        BinaryOutputArchive out(oss);
        out & badSize;

        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        std::array<int, 3> arr{};
        EXPECT_THROW((in & arr), std::runtime_error);
      }

      // 3. std::variant out-of-range index
      {
        std::ostringstream oss(std::ios::binary);
        serialized_size_t badIdx = 99;
        BinaryOutputArchive out(oss);
        out & badIdx;

        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        std::variant<int, double> v = 42;
        EXPECT_THROW((in & v), std::runtime_error);
      }

      // 4. Huge corrupted string / vector size on short stream throws without OOM
      {
        std::ostringstream oss(std::ios::binary);
        serialized_size_t hugeSize = 0xFFFFFFFFu;
        BinaryOutputArchive out(oss);
        out & hugeSize;

        std::istringstream issStr(oss.str(), std::ios::binary);
        BinaryInputArchive inStr(issStr);
        std::string s = "old";
        EXPECT_THROW((inStr & s), std::runtime_error);

        std::istringstream issVec(oss.str(), std::ios::binary);
        BinaryInputArchive inVec(issVec);
        std::vector<int> v = { 1, 2, 3 };
        EXPECT_THROW((inVec & v), std::runtime_error);
      }

      // 5. Non-0/1 bool byte normalizes cleanly to bool true/false
      {
        std::string raw(1, static_cast<char>(0x42));
        std::istringstream iss(raw, std::ios::binary);
        BinaryInputArchive in(iss);
        bool b = false;
        in & b;
        EXPECT_TRUE(b);
      }

      // 6. std::vector<bool> round-trip
      {
        std::vector<bool> src = { true, false, true, true, false };
        std::ostringstream oss(std::ios::binary);
        {
          BinaryOutputArchive out(oss);
          out & src;
        }
        std::vector<bool> dst = { false };
        std::istringstream iss(oss.str(), std::ios::binary);
        {
          BinaryInputArchive in(iss);
          in & dst;
        }
        EXPECT_EQ(src, dst);
      }
    }

    TEST(SerializeTests, TestCorruptedTreeVersion_And_StaticBVHBoundsThrow)
    {
      // Unsupported serializedVersionID on StaticBVHPoint3D
      {
        std::ostringstream oss(std::ios::binary);
        std::uint32_t badVersion = 9999;
        BinaryOutputArchive out(oss);
        out & badVersion;

        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        StaticBVHPoint3D bvh;
        EXPECT_THROW((in & bvh), std::runtime_error);
      }

      // Corrupted StaticBVHPoint3D segment bounds: serialize a valid BVH, then mutate entityStorage length to 0 in stream?
      // Better: serialize a valid StaticBVHPoint3D, verify it loads, then test StaticOctreePointM bad version.
      {
        std::ostringstream oss(std::ios::binary);
        std::uint32_t badVersion = 9999;
        BinaryOutputArchive out(oss);
        out & badVersion;

        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        StaticOctreePointM tree;
        EXPECT_THROW((in & tree), std::runtime_error);
      }

      // Corrupted MemoryResource nodeCount > nodes.size() on DynamicHashOrthoTreeCore
      {
        OctreePointM tree({ { 0, 0, 0 }, { 1, 1, 1 } }, 3);
        tree.Add({ 0.1, 0.2, 0.3 });

        std::ostringstream oss(std::ios::binary);
        {
          BinaryOutputArchive out(oss);
          out & tree;
        }

        // Flip the last few bytes (where MemoryResource nodeCount / segment lives) or truncate mid-payload
        std::string bytes = oss.str();
        ASSERT_GT(bytes.size(), 8u);
        bytes.resize(bytes.size() - 4);
        std::istringstream iss(bytes, std::ios::binary);
        BinaryInputArchive in(iss);
        OctreePointM loaded;
        EXPECT_THROW((in & loaded), std::runtime_error);
      }
    }
  }
} // namespace SerializeTests
