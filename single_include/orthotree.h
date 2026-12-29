/*
MIT License

Copyright (c) 2021 Attila Csikós

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

/*
 * OrthoTree - Single Header Edition
 * Amalgamated version containing Octree, BVH, and Serialization modules.
 * Generated automatically.
 */

#pragma once

// --- Standard Library Dependencies ---
#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <cassert>
#include <climits>
#include <cmath>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <forward_list>
#include <functional>
#include <iostream>
#include <iterator>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <queue>
#include <ranges>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>
#include <version>


#ifndef ORTHOTREE__OCTREE_H_INCLUDED
#define ORTHOTREE__OCTREE_H_INCLUDED

#if defined(ORTHOTREE__USE_PMR) || defined(_MSC_VER)
#ifndef ORTHOTREE__DISABLE_PMR
#define ORTHOTREE_IS_PMR_USED
#endif // !ORTHOTREE__DISABLE_PMR
#endif


namespace OrthoTree
{
  // Bitset helpers for higher dimensions

  template<std::size_t N>
  using bitset_arithmetic = std::bitset<N>;

  template<std::size_t N>
  constexpr auto operator<=>(bitset_arithmetic<N> const& lhs, bitset_arithmetic<N> const& rhs) noexcept
  {
    using R = std::strong_ordering;
    for (std::size_t i = 0, id = N - 1; i < N; ++i, --id)
      if (lhs[id] ^ rhs[id])
        return lhs[id] ? R::greater : R::less;

    return R::equal;
  }

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wbitwise-instead-of-logical"
#endif
  template<std::size_t N>
  bitset_arithmetic<N> operator+(bitset_arithmetic<N> const& lhs, bitset_arithmetic<N> const& rhs) noexcept
  {
    auto result = bitset_arithmetic<N>();
    bool carry = false;
    for (std::size_t i = 0; i < N; ++i)
    {
      result.set(i, (lhs[i] ^ rhs[i]) ^ carry);
      carry = (lhs[i] & rhs[i]) | (lhs[i] & carry) | (rhs[i] & carry);
    }

    assert(!carry); // unhandled overflow
    return result;
  }

  template<std::size_t N>
  constexpr bitset_arithmetic<N> operator-(bitset_arithmetic<N> result, bitset_arithmetic<N> const& rhs) noexcept
  {
    bool borrow = false;
    for (std::size_t index = 0; index < N; ++index)
    {
      bool lhsBit = result[index];
      bool rhsBit = rhs[index];
      result.set(index, lhsBit ^ rhsBit ^ borrow);
      borrow = (!lhsBit & (rhsBit | borrow)) | (lhsBit & rhsBit & borrow);
    }
    return result;
  }
#ifdef __clang__
#pragma clang diagnostic pop
#endif

  template<std::size_t N>
  bitset_arithmetic<N> operator+(bitset_arithmetic<N> const& lhs, std::size_t rhs) noexcept
  {
    return lhs + bitset_arithmetic<N>(rhs);
  }

  template<std::size_t N>
  bitset_arithmetic<N> operator-(bitset_arithmetic<N> const& lhs, std::size_t rhs) noexcept
  {
    return lhs - bitset_arithmetic<N>(rhs);
  }

  template<std::size_t N>
  bitset_arithmetic<N> operator*(bitset_arithmetic<N> const& lhs, bitset_arithmetic<N> const& rhs) noexcept
  {
    auto constexpr mult = [](bitset_arithmetic<N> const& lhs, bitset_arithmetic<N> const& rhs) {
      auto result = bitset_arithmetic<N>{};
      for (std::size_t i = 0; i < N; ++i)
        if (lhs[i])
          result = result + (rhs << i);

      return result;
    };

    return lhs.count() < rhs.count() ? mult(lhs, rhs) : mult(rhs, lhs);
  }

  template<std::size_t N>
  bitset_arithmetic<N> operator*(bitset_arithmetic<N> const& lhs, std::size_t rhs) noexcept
  {
    return lhs * bitset_arithmetic<N>(rhs);
  }

  template<std::size_t N>
  bitset_arithmetic<N> operator*(std::size_t rhs, bitset_arithmetic<N> const& lhs) noexcept
  {
    return lhs * bitset_arithmetic<N>(rhs);
  }

  struct bitset_arithmetic_compare final
  {
    template<std::size_t N>
    constexpr bool operator()(bitset_arithmetic<N> const& lhs, bitset_arithmetic<N> const& rhs) const noexcept
    {
      return lhs < rhs;
    }
  };

  namespace detail
  {
    template<std::size_t N>
    int bit_width(bitset_arithmetic<N> const& val) noexcept
    {
      for (uint32_t i = N; i > 0; --i)
        if (val[i - 1])
          return i;

      return 0;
    }

    template<std::unsigned_integral T>
    constexpr int bit_width(T val) noexcept
    {
      return std::bit_width(val);
    }
  } // namespace detail

} // namespace OrthoTree


namespace OrthoTree
{
#ifdef ORTHOTREE_INDEX_T__SIZE_T
  using index_t = std::size_t;
#else
#ifdef ORTHOTREE_INDEX_T__UINT_FAST32_T
  using index_t = std::uint_fast32_t;
#else
#ifdef ORTHOTREE_INDEX_T__INT
  using index_t = int;
#else
  using index_t = std::uint32_t;
#endif // ORTHOTREE_INDEX_INT
#endif // ORTHOTREE_INDEX_T__UINT_FAST32_T
#endif // ORTHOTREE_INDEX_T__SIZE_T

#ifdef ORTHOTREE__LARGE_DATASET
  using serialized_size_t = std::uint64_t;
  using storage_index_t = std::uint64_t;
#else
  using serialized_size_t = std::uint32_t;
  using storage_index_t = std::uint32_t;
#endif

  // Type of the dimension
  using dim_t = uint32_t;

  // Type of depth
  using depth_t = uint32_t;
  constexpr depth_t INVALID_DEPTH = 31;
  constexpr depth_t MAX_DEPTH_ID = 30;

  // Grid id
  using GridID = uint32_t;
  constexpr GridID INVALID_GRIDID = std::numeric_limits<GridID>::max();

  enum class LogicalOperator
  {
    And,
    Or
  };

  // Enum of entity geometry type
  enum class GeometryType
  {
    Point,
    Box,
    // Mixed // Not supported yet
  };

  enum class RangeSearchMode
  {
    Inside,
    Overlap
  };


  // Enum of relation with Planes
  enum class PlaneRelation : char
  {
    Negative,
    Hit,
    Positive
  };

  enum class InsertionMode
  {
    Balanced,
    LowestLeaf,
    ExistingLeaf
  };

  namespace ExecutionTags
  {
    // Sequential execution tag
    struct Sequential
    {};

    // Parallel execution tag
    struct Parallel
    {};
  } // namespace ExecutionTags

  using SeqExec = ExecutionTags::Sequential;
  using ParExec = ExecutionTags::Parallel;
  auto constexpr SEQ_EXEC = SeqExec{};
  auto constexpr PAR_EXEC = ParExec{};


  namespace detail
  {
    template<typename TVector>
    struct BoundingBoxMinPointAndSize
    {
      TVector minPoint{};
      TVector size{};
    };

    template<typename TBegin, typename TLength>
    struct Segment
    {
      using Begin = TBegin;
      using Length = TLength;

      TBegin begin;
      TLength length;

      constexpr Segment() noexcept
      : begin(0)
      , length(0)
      {}
      constexpr Segment(TBegin b, TLength l) noexcept
      : begin(b)
      , length(l)
      {}
    };

    struct NodeStorage256
    {
      using NodeSegmentIndex = uint8_t;
      using EntitySegment = Segment<uint8_t, uint8_t>;

      std::vector<NodeSegmentIndex> nodeChildSegmentBegins;
      std::vector<EntitySegment> nodeEntitySegment;
    };

    struct NodeStorage65536
    {
      using NodeSegmentIndex = uint16_t;
      using EntitySegment = Segment<uint16_t, uint16_t>;

      std::vector<NodeSegmentIndex> nodeChildSegmentBegins;
      std::vector<EntitySegment> nodeEntitySegment;
    };

    struct NodeStorageGeneral
    {
      using NodeSegmentIndex = uint32_t;
      using EntitySegment = Segment<storage_index_t, storage_index_t>;
      std::vector<NodeSegmentIndex> nodeChildSegmentBegins;
      std::vector<EntitySegment> nodeEntitySegment;
    };

    template<typename TVector>
    struct NodeGeometryData
    {
      TVector minPoint;
      TVector size;
    };
  } // namespace detail
} // namespace OrthoTree

#if __has_include(<execution>)
#include <execution>
#endif


#if defined(__cpp_lib_unreachable) && (__cpp_lib_unreachable >= 202202L)
#define ORTHOTREE_UNREACHABLE() std::unreachable()
#elif defined(_MSC_VER)
#define ORTHOTREE_UNREACHABLE() __assume(0)
#elif defined(__GNUC__) || defined(__clang__)
#define ORTHOTREE_UNREACHABLE() __builtin_unreachable()
#else
#define ORTHOTREE_UNREACHABLE() std::abort()
#endif


#if (defined(__BMI2__) || (defined(_MSC_VER) && defined(__AVX2__))) && (defined(_M_X64) || defined(__x86_64__) || defined(__amd64__))
#ifdef __has_include
#if __has_include(<immintrin.h>)
#include <immintrin.h>
#define ORTHOTREE_BMI2_PDEP_AVAILABLE 1
#endif
#endif
#endif

#if defined(__clang__)
#define ORTHOTREE_LOOPIVDEP
#elif defined(__INTEL_COMPILER)
#define ORTHOTREE_LOOPIVDEP _Pragma("ivdep")
#elif defined(__GNUC__)
#define ORTHOTREE_LOOPIVDEP _Pragma("GCC ivdep")
#elif defined(_MSC_VER)
#define ORTHOTREE_LOOPIVDEP _Pragma("loop(ivdep)")
#else
#define ORTHOTREE_LOOPIVDEP
#endif

#if defined(_MSC_VER)
#define ORTHOTREE_FORCEINLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define ORTHOTREE_FORCEINLINE inline __attribute__((always_inline))
#else
#define ORTHOTREE_FORCEINLINE inline
#endif

#ifndef ORTHOTREE_CRASH
#define ORTHOTREE_CRASH_UNDEF
#define ORTHOTREE_CRASH(errorMessage) \
  do                                  \
  {                                   \
    assert(false && errorMessage);    \
    std::terminate();                 \
  } while (0)
#endif // !ORTHOTREE_CRASH

#ifndef ORTHOTREE_CRASH_IF
#define ORTHOTREE_CRASH_IF_UNDEF
#define ORTHOTREE_CRASH_IF(cond, errorMessage) \
  do                                           \
  {                                            \
    if (cond)                                  \
    {                                          \
      ORTHOTREE_CRASH(errorMessage);           \
    }                                          \
  } while (0)
#endif // !ORTHOTREE_CRASH_IF

#ifdef __cpp_lib_execution
#define ORTHOTREE_EXEC_POL_DEF(e) \
  (void)execMode;                 \
  std::conditional_t<std::is_same_v<TExecMode, ExecutionTags::Parallel>, std::execution::parallel_unsequenced_policy, std::execution::unsequenced_policy> constexpr e
#define ORTHOTREE_EXEC_POL_PAR_DEF(e) \
  (void)execMode;                     \
  std::conditional_t<std::is_same_v<TExecMode, ExecutionTags::Parallel>, std::execution::parallel_policy, std::execution::sequenced_policy> constexpr e
#define ORTHOTREE_EXEC_POL_ADD(e) e,
#else
#define ORTHOTREE_EXEC_POL_DEF(e)
#define ORTHOTREE_EXEC_POL_PAR_DEF(e)
#define ORTHOTREE_EXEC_POL_ADD(e)
#endif

namespace OrthoTree::detail
{
  inline unsigned int GetParallelWorkerCount() noexcept
  {
#ifdef __cpp_lib_execution
    auto const count = std::thread::hardware_concurrency();
    return count > 0u ? count : 1u;
#else
    return 1u;
#endif
  }
} // namespace OrthoTree::detail


#ifdef __cpp_lib_constexpr_inplace_vector
#include <inplace_vector>
#else
#endif

namespace OrthoTree::detail
{
#ifdef __cpp_lib_constexpr_inplace_vector
  template<typename T, std::size_t N>
  using inplace_vector = std::inplace_vector<T, N>;

#else

  template<typename T, std::size_t N>
  class inplace_vector
  {
  private:
    using container = std::array<T, N>;

  public:
    using value_type = typename container::value_type;
    using reference = T&;
    using const_reference = const T&;
    using size_type = typename std::size_t;
    using iterator = container::iterator;
    using const_iterator = container::const_iterator;

  public:
    constexpr inplace_vector() = default;

    template<typename... TVals>
    constexpr T& emplace_back(TVals&&... value) noexcept
    {
      assert(m_size < N);
      m_stack[m_size] = T(std::forward<TVals>(value)...);
      return m_stack[m_size++];
    }


    constexpr void push_back(const T& value) noexcept
    {
      assert(m_size < N);
      m_stack[m_size] = value;
      ++m_size;
    }

    constexpr void push_back(T&& value) noexcept
    {
      assert(m_size < N);
      m_stack[m_size] = std::move(value);
      ++m_size;
    }

    constexpr void pop_back() noexcept
    {
      assert(m_size > 0);
      --m_size;
    }

    constexpr reference operator[](std::size_t index) noexcept { return m_stack[index]; }
    constexpr const_reference operator[](std::size_t index) const noexcept { return m_stack[index]; }

    constexpr reference front() noexcept { return m_stack.front(); }
    constexpr const_reference front() const noexcept { return m_stack.front(); }

    constexpr reference back() noexcept { return m_stack[m_size - 1]; }
    constexpr const_reference back() const noexcept { return m_stack[m_size - 1]; }

    constexpr T* data() noexcept { return m_stack.data(); }
    constexpr const T* data() const noexcept { return m_stack.data(); }

    constexpr std::size_t size() const noexcept { return m_size; }
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr std::size_t capacity() const noexcept { return N; }

    constexpr iterator insert(const_iterator whereIt, T const& val) noexcept
    {
      assert(m_size < N);
      auto non_const_it = begin() + (whereIt - begin());
      auto valueCopy = val;
      std::move_backward(non_const_it, end(), end() + 1);
      *non_const_it = std::move(valueCopy);
      ++m_size;
      return non_const_it;
    }

    constexpr iterator insert(const_iterator whereIt, T&& val) noexcept
    {
      assert(m_size < N);
      auto non_const_it = begin() + (whereIt - begin());
      auto valueMove = std::move(val);
      std::move_backward(non_const_it, end(), end() + 1);
      *non_const_it = std::move(valueMove);
      ++m_size;
      return non_const_it;
    }

    constexpr iterator erase(const_iterator it) noexcept
    {
      assert(m_size > 0);
      auto non_const_it = begin() + (it - begin());
      if (non_const_it >= begin() && non_const_it < end())
      {
        std::move(non_const_it + 1, end(), non_const_it);
        --m_size;
        return non_const_it;
      }
      return end();
    }

    constexpr void clear() noexcept { m_size = 0; }

    constexpr iterator begin() noexcept { return m_stack.begin(); }
    constexpr iterator end() noexcept { return m_stack.begin() + m_size; }

    constexpr const_iterator begin() const noexcept { return m_stack.begin(); }
    constexpr const_iterator end() const noexcept { return m_stack.begin() + m_size; }

    constexpr const_iterator cbegin() const noexcept { return m_stack.begin(); }
    constexpr const_iterator cend() const noexcept { return m_stack.begin() + m_size; }

  private:
    container m_stack;
    std::size_t m_size = 0;
  };
#endif
} // namespace OrthoTree::detail


namespace OrthoTree::detail
{
  using PageID = std::uint32_t;
  static constexpr PageID PRIMARY_PAGEID = 0;
  static constexpr PageID MAIN_PAGEID = PRIMARY_PAGEID; // legacy alias for serialization
  static constexpr PageID INVALID_PAGEID = std::numeric_limits<PageID>::max();

  template<typename T>
  using MemoryBlock = std::span<T>;

  template<typename T>
  struct MemorySegment
  {
    PageID pageID = PRIMARY_PAGEID;
    MemoryBlock<T> segment;
  };

  // RawPage: std::vector<T> like container without initialization
  template<typename T, typename Allocator = std::allocator<T>>
  class RawPage
  {
  public:
    constexpr RawPage() noexcept = default;
    constexpr RawPage(RawPage const&) = delete;
    constexpr RawPage& operator=(RawPage const&) = delete;

    constexpr RawPage(RawPage&& o) noexcept
    : m_data(o.m_data)
    , m_size(o.m_size)
    , m_capacity(o.m_capacity)
    {
      o.m_data = nullptr;
      o.m_size = o.m_capacity = 0;
    }

    constexpr RawPage& operator=(RawPage&& o) noexcept
    {
      if (this != &o)
      {
        Free();
        m_data = o.m_data;
        m_size = o.m_size;
        m_capacity = o.m_capacity;
        o.m_data = nullptr;
        o.m_size = o.m_capacity = 0;
      }
      return *this;
    }

    constexpr ~RawPage() noexcept { Free(); }

    constexpr void Allocate(std::size_t size, std::size_t capacity = -1)
    {
      Free();
      if (size == 0)
        return;

      m_capacity = capacity == -1 ? CalcCapacity(size) : capacity;
      m_data = Allocator{}.allocate(m_capacity);
      m_size = size;
      if constexpr (!std::is_trivially_copyable_v<T> && std::is_default_constructible_v<T>)
        std::uninitialized_default_construct_n(m_data, size);
    }

    constexpr void Free() noexcept
    {
      if (!m_data)
        return;

      if constexpr (!std::is_trivially_copyable_v<T> && std::is_default_constructible_v<T> && !std::is_trivially_destructible_v<T>)
        std::destroy_n(m_data, m_size);

      Allocator{}.deallocate(m_data, m_capacity);
      m_data = nullptr;
      m_size = m_capacity = 0;
    }

    // Resize: allocates more if needed (doubling capacity), default-constructs new elements.
    constexpr void Resize(std::size_t newSize)
    {
      if (newSize > m_capacity)
      {
        std::size_t newCapacity = CalcCapacity(newSize);
        T* nd = Allocator{}.allocate(newCapacity);
        if (m_data && m_size > 0)
        {
          if constexpr (std::is_trivially_copyable_v<T>)
            std::memcpy(nd, m_data, m_size * sizeof(T));
          else
            std::uninitialized_move_n(m_data, m_size, nd);
        }
        if constexpr (!std::is_trivially_copyable_v<T> && std::is_default_constructible_v<T>)
          std::uninitialized_default_construct_n(nd + m_size, newSize - m_size);
        Free();
        m_data = nd;
        m_capacity = newCapacity;
      }
      else
      {
        if (newSize > m_size)
        {
          if constexpr (!std::is_trivially_copyable_v<T> && std::is_default_constructible_v<T>)
            std::uninitialized_default_construct_n(m_data + m_size, newSize - m_size);
        }
        else if (newSize < m_size)
        {
          if constexpr (!std::is_trivially_destructible_v<T>)
            std::destroy_n(m_data + newSize, m_size - newSize);
        }
      }
      m_size = newSize;
    }

    constexpr T* Data() const noexcept { return m_data; }
    constexpr std::size_t Size() const noexcept { return m_size; }
    constexpr std::size_t Capacity() const noexcept { return m_capacity; }

  private:
    static constexpr std::size_t CalcCapacity(std::size_t size) noexcept
    {
      return std::clamp(std::bit_ceil(size), static_cast<std::size_t>(1.10 * size), static_cast<std::size_t>(1.30 * size));
    }

  private:
    T* m_data = nullptr;
    std::size_t m_size = 0;     // logical used size
    std::size_t m_capacity = 0; // physical allocation size
  };


  template<typename T>
  class AllocatorInterface
  {
  public:
    virtual ~AllocatorInterface() = default;
    virtual MemorySegment<T> Allocate(std::size_t capacity) = 0;
    virtual void Deallocate(MemorySegment<T>& segment) = 0;
    virtual bool TryToExtend(PageID pageID, MemoryBlock<T>& segment, std::size_t sizeIncrease) = 0;
    virtual bool TryToShrink(PageID pageID, MemoryBlock<T>& segment, std::size_t sizeDecrease) = 0;
    virtual void Reset() noexcept = 0;
  };


  template<typename T, std::size_t BUCKET_SIZE>
  class BucketAllocator : public AllocatorInterface<T>
  {
  public:
    static constexpr std::size_t POOL_SIZE = std::max<std::size_t>(64, 16 * 1024 / sizeof(T) / BUCKET_SIZE);
    struct Page
    {
    private:
      alignas(T) std::byte m_data[POOL_SIZE * BUCKET_SIZE * sizeof(T)];

    public:
      std::uint16_t pageOccupancy = 0;
      constexpr T* data() noexcept { return reinterpret_cast<T*>(m_data); }
    };

  public:
    constexpr explicit BucketAllocator() noexcept = default;
    constexpr explicit BucketAllocator(BucketAllocator&&) noexcept = default;
    constexpr BucketAllocator& operator=(BucketAllocator&&) noexcept = default;

    constexpr MemorySegment<T> Allocate(std::size_t size) override
    {
      assert(size <= BUCKET_SIZE);

      T* bucketPtr = nullptr;
      PageID pageID = 0;

      if (m_freeList.empty())
      {
        if (m_pages.empty() || m_cursor == POOL_SIZE * BUCKET_SIZE)
        {
          m_pages.emplace_back(new Page);
          m_cursor = 0;
        }

        pageID = PageID(m_pages.size() - 1);
        bucketPtr = m_pages.back()->data() + m_cursor;
        m_cursor += BUCKET_SIZE;
      }
      else
      {
        auto item = m_freeList.back();
        m_freeList.pop_back();
        pageID = item.first;
        bucketPtr = m_pages[pageID]->data() + item.second;
      }

      ++m_pages[pageID]->pageOccupancy;

      if constexpr (!std::is_trivially_copyable_v<T> && std::is_default_constructible_v<T>)
        std::uninitialized_default_construct_n(bucketPtr, size);

      return { pageID, std::span<T>(bucketPtr, size) };
    }

    constexpr void Deallocate(MemorySegment<T>& segment) override
    {
      assert(segment.pageID < m_pages.size());
      if (segment.pageID >= m_pages.size())
        return;

      if constexpr (!std::is_trivially_copyable_v<T> && std::is_default_constructible_v<T> && !std::is_trivially_destructible_v<T>)
        std::destroy_n(segment.segment.data(), segment.segment.size());

      assert(m_pages[segment.pageID]);
      assert(m_pages[segment.pageID]->pageOccupancy > 0);
      --m_pages[segment.pageID]->pageOccupancy;

      // If it matches the current cursor, just move cursor back
      if (segment.pageID == m_pages.size() - 1 && segment.segment.data() == (m_pages.back()->data() + (m_cursor - BUCKET_SIZE)))
      {
        m_cursor -= BUCKET_SIZE;
      }
      else
      {
        m_freeList.push_back({ segment.pageID, static_cast<std::uint16_t>(segment.segment.data() - m_pages[segment.pageID]->data()) });
      }

      // Recursive reclamation of terminal empty pages
      while (!m_pages.empty() && m_pages.back()->pageOccupancy == 0)
      {
        PageID const lastPageID = PageID(m_pages.size() - 1);
        std::erase_if(m_freeList, [lastPageID](auto const& p) { return p.first == lastPageID; });
        m_pages.pop_back();
        m_cursor = POOL_SIZE * BUCKET_SIZE;
      }
    }

    constexpr bool TryToExtend(PageID pageID, MemoryBlock<T>& segment, std::size_t sizeIncrease) override
    {
      assert(pageID < m_pages.size());
      if (pageID >= m_pages.size())
        return false;

      assert(m_pages[pageID]);
      auto const requestedSize = segment.size() + sizeIncrease;
      if (requestedSize > BUCKET_SIZE)
        return false;

      if constexpr (!std::is_trivially_copyable_v<T> && std::is_default_constructible_v<T>)
        std::uninitialized_default_construct_n(segment.data() + segment.size(), sizeIncrease);

      segment = std::span<T>(segment.data(), requestedSize);
      return true;
    }

    constexpr bool TryToShrink(PageID pageID, MemoryBlock<T>& segment, std::size_t sizeDecrease) override
    {
      assert(pageID < m_pages.size());
      if (pageID >= m_pages.size())
        return false;

      if (sizeDecrease == 0)
        return true;

      if (sizeDecrease >= segment.size())
        return false;

      assert(m_pages[pageID]);
      auto const requestedSize = segment.size() - sizeDecrease;
      if (requestedSize < 1)
        return false;

      if constexpr (!std::is_trivially_destructible_v<T>)
        std::destroy_n(segment.data() + requestedSize, sizeDecrease);

      segment = std::span<T>(segment.data(), requestedSize);
      return true;
    }

    constexpr void Reset() noexcept override
    {
      m_pages.clear();
      m_freeList.clear();
      m_cursor = 0;
    }

  private:
    std::vector<std::unique_ptr<Page>> m_pages;
    std::vector<std::pair<PageID, std::uint16_t>> m_freeList;
    std::uint16_t m_cursor = 0;

    static_assert(std::numeric_limits<decltype(m_cursor)>::max() > POOL_SIZE * BUCKET_SIZE);
  };


  template<typename T>
  class PagedHeapAllocator : public AllocatorInterface<T>
  {
  public:
    constexpr explicit PagedHeapAllocator() noexcept = default;

    constexpr MemorySegment<T> Allocate(std::size_t capacity) override
    {
      if (capacity == 0)
        return { INVALID_PAGEID, {} };

      PageID id = 0;
      if (!m_freeList.empty())
      {
        id = m_freeList.back();
        m_freeList.pop_back();
      }
      else
      {
        id = static_cast<PageID>(m_pages.size());
        m_pages.emplace_back();
      }

      m_pages[id].Allocate(capacity);
      return { id, std::span<T>(m_pages[id].Data(), capacity) };
    }

    constexpr void Deallocate(MemorySegment<T>& segment) override
    {
      if (segment.segment.empty() || segment.pageID == INVALID_PAGEID)
        return;

      PageID id = segment.pageID;
      assert(id < m_pages.size());
      m_pages[id].Free();

      if (id < m_pages.size() - 1)
      {
        m_freeList.push_back(id);
      }
      else
      {
        m_pages.pop_back();
        /*
        // Fully reclaim any trailing free pages
        while (!m_pages.empty())
        {
          auto lastId = static_cast<PageID>(m_pages.size() - 1);
          auto it = std::find(m_freeList.begin(), m_freeList.end(), lastId);
          if (it == m_freeList.end())
            break;

          m_freeList.erase(it);
          m_pages.pop_back();
        }
        */
      }
    }

    constexpr bool TryToExtend(PageID pageID, MemoryBlock<T>& segment, std::size_t sizeIncrease) override
    {
      assert(pageID < m_pages.size());
      auto const requestedSize = segment.size() + sizeIncrease;

      m_pages[pageID].Resize(requestedSize);
      segment = std::span<T>(m_pages[pageID].Data(), requestedSize);
      return true;
    }

    constexpr bool TryToShrink(PageID pageID, MemoryBlock<T>& segment, std::size_t sizeDecrease) override
    {
      assert(pageID < m_pages.size());
      if (sizeDecrease == 0)
        return true;

      if (sizeDecrease >= segment.size())
        return false;

      auto const requestedSize = segment.size() - sizeDecrease;
      if (requestedSize < 1)
        return false;

      m_pages[pageID].Resize(requestedSize);
      segment = std::span<T>(m_pages[pageID].Data(), requestedSize);
      return true;
    }

    constexpr void Reset() noexcept override
    {
      m_pages.clear();
      m_freeList.clear();
    }

  private:
    std::vector<RawPage<T>> m_pages;
    std::vector<PageID> m_freeList;
  };

  // ============================================================================
  // FixedBufferAllocator
  // Single pre-allocated buffer + address-sorted free list.
  //   • TryAllocate  : O(k) first-fit linear scan (k = free-segment count, typically < 32)
  //   • TryExtend    : O(log k) binary search
  //   • DeallocateRange : O(log k) binary search + O(k) insert/erase (rare)
  // Free list is kept sorted by begin address, enabling O(log k) neighbour
  // lookup during coalescing (vs. the old capacity-sorted scheme which needed
  // O(k) linear scans for FindConnecting/PrecedingFreeSegment).
  // ============================================================================
  template<typename T>
  class FixedBufferAllocator : public AllocatorInterface<T>
  {
  public:
#ifdef ORTHOTREE__LARGE_DATASET
    using Index = std::uint64_t;
#else
    using Index = std::uint32_t;
#endif

    static constexpr std::size_t MIN_SEGMENT_SIZE = 4;

  private:
    struct FreeSegment
    {
      Index begin = 0;
      Index capacity = 0;
    };

  public:
    constexpr void Init(std::size_t pageSize)
    {
      m_page.Allocate(pageSize + MIN_SEGMENT_SIZE, pageSize + MIN_SEGMENT_SIZE);
      m_free.clear();
      m_free.reserve(16);
      m_free.push_back({ 0, Index(m_page.Size()) });
    }

    // First-fit allocation: O(k) scan. Small leftover fragments (< MIN_SEGMENT_SIZE)
    // are consumed whole to avoid unusable slivers.
    constexpr MemorySegment<T> Allocate(std::size_t n) override
    {
      auto const requiredSize = Index(n);
      for (auto freeIt = m_free.begin(); freeIt != m_free.end(); ++freeIt)
      {
        if (freeIt->capacity < requiredSize)
          continue;

        T* ptr = m_page.Data() + freeIt->begin;
        auto const remaining = freeIt->capacity - requiredSize;

        if (remaining == 0)
        {
          m_free.erase(freeIt);
        }
        else
        {
          freeIt->begin += requiredSize;
          freeIt->capacity = remaining;
        }
        return {
          PRIMARY_PAGEID, { ptr, n }
        };
      }
      return { PRIMARY_PAGEID, {} };
    }

    // O(log k): extend seg into the immediately following free segment.
    constexpr bool TryToExtend(PageID /*pageID*/, MemoryBlock<T>& seg, std::size_t increase) override
    {
      if (seg.empty())
        return false;
      auto const endIdx = IndexOf(seg.data()) + Index(seg.size());
      auto const increase_ = Index(increase);

      auto it = LowerBoundBegin(endIdx);
      if (it == m_free.end() || it->begin != endIdx || it->capacity < increase_)
        return false;

      it->begin += increase_;
      it->capacity -= increase_;
      if (it->capacity == 0)
        m_free.erase(it);
      seg = std::span<T>(seg.data(), seg.size() + increase);
      return true;
    }

    // Return the tail `sizeDecrease` elements back to the free list and shrink seg.
    constexpr bool TryToShrink(PageID /*pageID*/, MemoryBlock<T>& seg, std::size_t sizeDecrease) override
    {
      if (sizeDecrease == 0)
        return true;
      if (seg.size() <= sizeDecrease)
        return false;
      DeallocateRange(std::span<T>(seg.data() + seg.size() - sizeDecrease, sizeDecrease));
      seg = seg.first(seg.size() - sizeDecrease);
      return true;
    }

    constexpr void Deallocate(MemorySegment<T>& seg) override
    {
      if (!seg.segment.empty())
        DeallocateRange(seg.segment);
    }

    constexpr void Reset() noexcept override
    {
      m_page.Free();
      m_free.clear();
    }

    // Copy-compact all non-empty spans into a single contiguous block at the
    // start of this page. Updates each span pointer in-place.
    // Precondition: this allocator is fresh / reset.
    constexpr void CompactInto(std::vector<std::span<T>*>& spans, std::size_t totalSize)
    {
      m_page.Resize(totalSize);
      if (m_page.Capacity() > totalSize)
        m_page.Resize(m_page.Capacity());
      T* dest = m_page.Data();
      for (auto* s : spans)
      {
        if (s->empty())
          continue;
        auto const n = s->size();
        if constexpr (std::is_trivially_copyable_v<T>)
          std::memcpy(dest, s->data(), n * sizeof(T));
        else
          std::uninitialized_copy_n(s->data(), n, dest);
        *s = std::span<T>(dest, n);
        dest += n;
      }
      m_free.clear();
      std::size_t remaining = m_page.Size() - totalSize;
      if (remaining > 0)
        m_free.push_back({ Index(totalSize), Index(remaining) });
    }

  private:
    constexpr Index IndexOf(T const* ptr) const noexcept { return Index(ptr - m_page.Data()); }

    // First free segment with begin >= val.
    constexpr auto LowerBoundBegin(Index val) noexcept
    {
      return std::lower_bound(m_free.begin(), m_free.end(), val, [](FreeSegment const& f, Index v) { return f.begin < v; });
    }

    // O(log k): return freed region to the free list, coalescing with neighbours.
    constexpr void DeallocateRange(std::span<T> seg)
    {
      auto const beginIdx = IndexOf(seg.data());
      auto const segSize = Index(seg.size());
      auto const endIdx = beginIdx + segSize;

      // First free segment that starts at or after the freed block's end.
      auto nextIt = LowerBoundBegin(endIdx);
      bool hasNext = (nextIt != m_free.end()) && (nextIt->begin == endIdx);

      // The potential predecessor is the entry immediately before nextIt.
      auto prevIt = nextIt;
      bool hasPrev = false;
      if (nextIt != m_free.begin())
      {
        --prevIt;
        hasPrev = (prevIt->begin + prevIt->capacity == beginIdx);
      }

      if (hasPrev && hasNext)
      {
        prevIt->capacity += segSize + nextIt->capacity; // merge all three
        m_free.erase(nextIt);
      }
      else if (hasPrev)
      {
        prevIt->capacity += segSize;
      }
      else if (hasNext)
      {
        nextIt->begin = beginIdx; // extend backwards
        nextIt->capacity += segSize;
      }
      else
      {
        m_free.insert(nextIt, FreeSegment{ beginIdx, segSize }); // new isolated block
      }

#ifdef _DEBUG
      if constexpr (std::is_integral_v<T>)
        std::fill(seg.begin(), seg.end(), std::numeric_limits<T>::max());
      assert(CheckFreeList());
#endif
    }

    [[maybe_unused]] constexpr bool CheckFreeList() const noexcept
    {
      for (std::size_t i = 1; i < m_free.size(); ++i)
        if (m_free[i - 1].begin + m_free[i - 1].capacity > m_free[i].begin)
          return false;
      return true;
    }

    template<typename T2>
    friend class MemoryResource;

  private:
    RawPage<T> m_page;
    std::vector<FreeSegment> m_free; // sorted ascending by begin address
  };

  template<typename T>
  class MemoryResource
  {
  public:
#ifdef ORTHOTREE__LARGE_DATASET
    using Index = std::uint64_t;
#else
    using Index = std::uint32_t;
#endif

    using MemorySegment = detail::MemorySegment<T>;

    static constexpr std::size_t MIN_SEGMENT_SIZE = FixedBufferAllocator<T>::MIN_SEGMENT_SIZE;
    static constexpr std::size_t DEFAULT_PAGE_SIZE = 4096 / sizeof(T);

  public:
    MemoryResource() = default;
    MemoryResource(MemoryResource const&) = delete;
    MemoryResource(MemoryResource&&) = default;
    MemoryResource& operator=(MemoryResource&&) = default;

    void Init(std::size_t firstPageSize = DEFAULT_PAGE_SIZE) { m_primary.Init(firstPageSize); }

    void Reset() noexcept
    {
      m_primary.Reset();
      m_bucket4.Reset();
      m_bucket8.Reset();
      m_bucket16.Reset();
      m_bucket24.Reset();
      m_bucket32.Reset();
      m_fallback.Reset();
    }


    MemorySegment Allocate(std::size_t capacity)
    {
      ORTHOTREE_CRASH_IF(capacity > std::numeric_limits<Index>::max(), "Too many elements. Use ORTHOTREE__LARGE_DATASET!");
      assert(capacity > 0);

      // Hot path: fixed primary buffer (cache-friendly, no heap round-trip)
      if (capacity > 32)
      {
        if (auto ms = m_primary.Allocate(capacity); !ms.segment.empty())
          return ms;
      }

      // Bucket allocators for small, frequent allocations
      auto bucketIndex = (capacity - 1) / 4;
      switch (bucketIndex)
      {
      case 0: {
        auto ms = m_bucket4.Allocate(capacity);
        ms.pageID = GetGlobalPageID(ms.pageID, 0);
        return ms;
      }
      case 1: {
        auto ms = m_bucket8.Allocate(capacity);
        ms.pageID = GetGlobalPageID(ms.pageID, 1);
        return ms;
      }
      case 2:
      case 3: {
        auto ms = m_bucket16.Allocate(capacity);
        ms.pageID = GetGlobalPageID(ms.pageID, 2);
        return ms;
      }
      case 4:
      case 5: {
        auto ms = m_bucket24.Allocate(capacity);
        ms.pageID = GetGlobalPageID(ms.pageID, 3);
        return ms;
      }
      case 6:
      case 7: {
        auto ms = m_bucket32.Allocate(capacity);
        ms.pageID = GetGlobalPageID(ms.pageID, 4);
        return ms;
      }
      default: {
        auto ms = m_fallback.Allocate(capacity);
        ++ms.pageID;
        return ms;
      }
      }
    }

    MemorySegment AllocatePrimary(std::size_t capacity)
    {
      ORTHOTREE_CRASH_IF(capacity > std::numeric_limits<Index>::max(), "Too many elements. Use ORTHOTREE__LARGE_DATASET!");
      assert(capacity > 0);

      if (auto ms = m_primary.Allocate(capacity); !ms.segment.empty())
        return ms;

      return Allocate(capacity);
    }

    void Deallocate(MemorySegment const& ms)
    {
      if (ms.segment.empty())
        return;

      auto localMs = ms;

      if (ms.pageID == PRIMARY_PAGEID)
      {
        m_primary.Deallocate(localMs);
      }
      else if (IsBucketPageID(ms.pageID))
      {
        localMs.pageID = GetLocalPageID(ms.pageID);
        switch (GetBucketIndex(ms.pageID))
        {
        case 0: m_bucket4.Deallocate(localMs); break;
        case 1: m_bucket8.Deallocate(localMs); break;
        case 2: m_bucket16.Deallocate(localMs); break;
        case 3: m_bucket24.Deallocate(localMs); break;
        case 4: m_bucket32.Deallocate(localMs); break;
        default: break;
        }
      }
      else
      {
        localMs.pageID = GetLocalPageID(ms.pageID);
        m_fallback.Deallocate(localMs);
      }
    }

    AllocatorInterface<T>& GetAllocator(PageID pageID) noexcept
    {
      if (pageID == PRIMARY_PAGEID)
      {
        return m_primary;
      }
      else if (IsBucketPageID(pageID))
      {
        switch (GetBucketIndex(pageID))
        {
        case 0: return m_bucket4;
        case 1: return m_bucket8;
        case 2: return m_bucket16;
        case 3: return m_bucket24;
        case 4: return m_bucket32;
        default: return m_fallback;
        }
      }
      else
      {
        return m_fallback;
      }
    }

    void IncreaseSegment(MemorySegment& ms, std::size_t sizeIncrease)
    {
      if (ms.segment.empty())
      {
        ms = Allocate(sizeIncrease);
        return;
      }

      auto& allocator = GetAllocator(ms.pageID);
      if (allocator.TryToExtend(GetLocalPageID(ms.pageID), ms.segment, sizeIncrease))
        return;

      auto newMs = Allocate(ms.segment.size() + sizeIncrease);
      CopyOrMove(ms.segment, newMs.segment);
      Deallocate(ms);
      ms = newMs;
    }

    void DecreaseSegment(MemorySegment& ms, std::size_t sizeDecrease)
    {
      if (ms.segment.empty() || sizeDecrease == 0)
        return;
      assert(ms.segment.size() >= sizeDecrease);

      auto& allocator = GetAllocator(ms.pageID);
      if (allocator.TryToShrink(GetLocalPageID(ms.pageID), ms.segment, sizeDecrease))
        return;

      if (sizeDecrease < ms.segment.size())
      {
        auto newMs = Allocate(ms.segment.size() - sizeDecrease);
        CopyOrMove(ms.segment.first(ms.segment.size() - sizeDecrease), newMs.segment);
        Deallocate(ms);
        ms = newMs;
      }
      else
      {
        Deallocate(ms);
        ms = {};
      }
    }

    // Copy-compact all segments into a single contiguous block in dst.
    // Updates each MemorySegment pointer to refer to the new location.
    // After this call every segment has pageID == PRIMARY_PAGEID.
    void Clone(MemoryResource& dst, std::vector<MemorySegment*> memorySegments) const
    {
      assert(&dst != this);
      std::size_t totalSize = 0;
      for (auto* pms : memorySegments)
        totalSize += pms->segment.size();

      std::vector<std::span<T>*> spans;
      spans.reserve(memorySegments.size());
      for (auto* pms : memorySegments)
        spans.push_back(&pms->segment);

      dst.m_primary.CompactInto(spans, totalSize);
      dst.m_bucket4.Reset();
      dst.m_bucket8.Reset();
      dst.m_bucket16.Reset();
      dst.m_bucket24.Reset();
      dst.m_bucket32.Reset();
      dst.m_fallback.Reset();

      for (auto* pms : memorySegments)
        pms->pageID = PRIMARY_PAGEID;
    }

  private:
    static constexpr bool IsBucketPageID(PageID pageID) noexcept { return pageID >= (1u << 31); }
    static constexpr int GetBucketIndex(PageID pageID) noexcept { return static_cast<int>((pageID >> 28) & 0x7); }

    static constexpr PageID GetLocalPageID(PageID pageID) noexcept
    {
      if (IsBucketPageID(pageID))
        return pageID & 0x0FFFFFFF;

      if (pageID == PRIMARY_PAGEID)
        return PRIMARY_PAGEID;

      return pageID - 1;
    }

    static constexpr PageID GetGlobalPageID(PageID localPageID, int bucketIndex) noexcept
    {
      return (1u << 31) | (static_cast<uint32_t>(bucketIndex) << 28) | localPageID;
    }

    static void CopyOrMove(MemoryBlock<T> const& src, MemoryBlock<T>& dst) noexcept
    {
      if constexpr (std::is_trivially_copyable_v<T>)
        std::memcpy(dst.data(), src.data(), src.size() * sizeof(T));
      else
        std::uninitialized_move_n(src.data(), src.size(), dst.data());
    }

  private:
    /*
      Version 0 -> 1: m_memorySize from std::size_t to serialized_size_t
    */
    static constexpr uint32_t SERIALIZED_VERSION_ID = 1;

    template<typename TData, typename TNodeMap>
    friend class MemoryResourceSerializerProxy;

    template<typename TArchive, typename TData, typename TNodes>
    friend void serialize(TArchive& ar, MemoryResource<TData>& memoryResource, TNodes& nodes);

  private:
    FixedBufferAllocator<T> m_primary;
    BucketAllocator<T, 4> m_bucket4;
    BucketAllocator<T, 8> m_bucket8;
    BucketAllocator<T, 16> m_bucket16;
    BucketAllocator<T, 24> m_bucket24;
    BucketAllocator<T, 32> m_bucket32;
    PagedHeapAllocator<T> m_fallback;
  };
} // namespace OrthoTree::detail


#if __has_include(<execution>)
#include <execution>
#endif


#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wreturn-type"
#endif

#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#endif

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4715)
#endif

namespace OrthoTree::detail
{
  template<typename T>
  struct IsStdOptional : std::false_type
  {
    using BaseType = T;
  };

  template<typename U>
  struct IsStdOptional<std::optional<U>> : std::true_type
  {
    using BaseType = U;
  };

  template<typename T>
  constexpr bool IsStdOptionalV = IsStdOptional<T>::value;

  template<typename T>
  struct IsStdFunction : std::false_type
  {};

  template<typename R, typename... Args>
  struct IsStdFunction<std::function<R(Args...)>> : std::true_type
  {};

  template<typename T>
  constexpr bool IsStdFunctionV = IsStdFunction<std::remove_cvref_t<T>>::value;

  template<typename T>
  constexpr bool isnan(T value) noexcept
  {
    if constexpr (std::is_integral_v<T>)
    {
      return false;
    }
    else
    {
      if (std::is_constant_evaluated())
        return value != value;

      return std::isnan(value);
    }
  }

  template<typename T>
  constexpr bool isfinite(T value) noexcept
  {
    if constexpr (std::is_integral_v<T>)
    {
      return true;
    }
    else
    {
      if (std::is_constant_evaluated())
      {
        if (value != value)
          return false;
        if constexpr (std::numeric_limits<T>::has_infinity)
        {
          auto const inf = std::numeric_limits<T>::infinity();
          return value != inf && value != -inf;
        }
        else
        {
          return true;
        }
      }

      return std::isfinite(value);
    }
  }


  template<size_t... Is, class F>
  constexpr void static_for_impl(std::index_sequence<Is...>, F&& f) noexcept
  {
    (f(static_cast<uint32_t>(std::integral_constant<size_t, Is>{})), ...);
  }

  template<size_t N, class F>
  constexpr void static_for(F&& f) noexcept
  {
    if constexpr (N < 16)
    {
      static_for_impl(std::make_index_sequence<N>{}, std::forward<F>(f));
    }
    else
    {
      constexpr uint32_t uintN = static_cast<uint32_t>(N);
      ORTHOTREE_LOOPIVDEP
      for (uint32_t i = 0; i < uintN; ++i)
        f(i);
    }
  }

  template<typename T>
  struct is_reference_stable : std::false_type
  {};

  // Standard pointer-stable containers
  template<typename T, std::size_t N>
  struct is_reference_stable<std::array<T, N>> : std::true_type
  {};
  template<typename... T>
  struct is_reference_stable<std::list<T...>> : std::true_type
  {};
  template<typename... T>
  struct is_reference_stable<std::forward_list<T...>> : std::true_type
  {};
  template<typename... T>
  struct is_reference_stable<std::map<T...>> : std::true_type
  {};
  template<typename... T>
  struct is_reference_stable<std::set<T...>> : std::true_type
  {};
  template<typename... T>
  struct is_reference_stable<std::multimap<T...>> : std::true_type
  {};
  template<typename... T>
  struct is_reference_stable<std::multiset<T...>> : std::true_type
  {};
  template<typename... T>
  struct is_reference_stable<std::unordered_map<T...>> : std::true_type
  {};
  template<typename... T>
  struct is_reference_stable<std::unordered_set<T...>> : std::true_type
  {};
  template<typename... T>
  struct is_reference_stable<std::unordered_multimap<T...>> : std::true_type
  {};
  template<typename... T>
  struct is_reference_stable<std::unordered_multiset<T...>> : std::true_type
  {};

  template<typename T>
  constexpr bool is_reference_stable_v = is_reference_stable<T>::value;

  template<typename... Handlers>
  struct Overloaded : Handlers...
  {
    using Handlers::operator()...;
  };

  template<typename... Handlers>
  Overloaded(Handlers...) -> Overloaded<Handlers...>;

  template<typename VariantT, typename... Handlers>
  decltype(auto) VisitVariant(VariantT&& variant, Handlers&&... handlers)
  {
    static_assert(std::variant_size_v<std::remove_reference_t<VariantT>> > 0, "VisitVariant requires a std::variant");

    auto overloaded = Overloaded<std::decay_t<Handlers>...>{ std::forward<Handlers>(handlers)... };

    return std::visit(overloaded, std::forward<VariantT>(variant));
  }

  template<typename VariantT, typename... Handlers>
  decltype(auto) VisitVariant(VariantT const& variant, Handlers&&... handlers)
  {
    static_assert(std::variant_size_v<std::remove_reference_t<VariantT>> > 0, "VisitVariant requires a std::variant");

    auto overloaded = Overloaded<std::decay_t<Handlers>...>{ std::forward<Handlers>(handlers)... };

    return std::visit(overloaded, variant);
  }


  // Trait to check if TOrthoTreeCore::Create() has maxDepthID and boxSpace parameters
  template<typename TCore>
  concept HasCreateWithBoxSpace = requires(
    TCore& tree,
    typename TCore::EA::EntityContainerView entities,
    std::optional<depth_t> maxDepthID,
    std::optional<typename TCore::GA::Box> boxSpace,
    std::size_t maxElementNoInNode,
    SeqExec execMode) { TCore::Create(tree, entities, maxDepthID, boxSpace, maxElementNoInNode, execMode); };

  template<typename TCore>
  inline constexpr bool HasCreateWithBoxSpaceV = HasCreateWithBoxSpace<TCore>;


  // Trait to check if TOrthoTreeCore::Create() has NO maxDepthID and boxSpace parameters (typical for BVH)
  template<typename TCore>
  concept HasCreateSimple = requires(TCore& tree, typename TCore::EA::EntityContainerView entities, std::size_t maxElementNoInNode, SeqExec execMode) {
    TCore::Create(tree, entities, maxElementNoInNode, execMode);
  };

  template<typename TCore>
  inline constexpr bool HasCreateSimpleV = HasCreateSimple<TCore>;


  template<typename TContainer, typename TKey>
  concept HasAt = requires(TContainer container, TKey key) { container.at(key); };

  template<typename T>
  concept HasFirst = requires(T value) { value.first; };
  template<typename T>
  concept HasSecond = requires(T value) { value.second; };

  template<typename, typename key_type = std::void_t<>>
  struct container_key_type
  {
    using type = index_t;
  };

  template<typename TContainer>
  struct container_key_type<TContainer, std::void_t<typename TContainer::key_type>>
  {
    using type = TContainer::key_type;
  };


  template<typename T, std::size_t N>
  constexpr index_t getID(std::array<T, N> const& container, T const& value) noexcept
  {
    return index_t(std::distance(container.data(), &value));
  }

  template<typename T>
  constexpr index_t getID(std::vector<T> const& container, T const& value) noexcept
  {
    return index_t(std::distance(container.data(), &value));
  }


  template<typename T, std::size_t Extent>
  constexpr index_t getID(std::span<T, Extent> const& container, std::type_identity_t<T> const& value) noexcept
  {
    return index_t(std::distance<T const*>(container.data(), &value));
  }

  template<typename TContainer>
  constexpr typename TContainer::key_type getKeyPart(TContainer const&, typename TContainer::value_type const& value) noexcept
    requires(HasFirst<typename TContainer::value_type>)
  {
    return value.first;
  }

  template<typename TValue>
  constexpr auto getKeyPart(TValue const& value) noexcept
  {
    return value.first;
  }

  template<typename TContainer>
  constexpr index_t getKeyPart(TContainer const& container, typename TContainer::value_type const& value) noexcept
    requires(std::contiguous_iterator<typename TContainer::iterator>)
  {
    return index_t(std::distance(&container[0], &value));
  }

  template<typename T>
  constexpr const auto& getValuePart(T const& value) noexcept
    requires(HasSecond<T>)
  {
    return value.second;
  }

  template<typename value_type>
  constexpr const auto& getValuePart(value_type const& value) noexcept
  {
    return value;
  }

  template<typename value_type, typename entity_type>
  constexpr void setValuePart(value_type& value, entity_type const& entity) noexcept
    requires(HasSecond<value_type>)
  {
    value.second = entity;
  }

  template<typename value_type, typename entity_type>
  constexpr void setValuePart(value_type& value, entity_type const& entity) noexcept
  {
    value = entity;
  }


  template<typename TContainer, typename TKey>
  concept HasMapFind = requires(TContainer& c, TKey const& k) { c.find(k)->second; };

  template<typename TContainer, typename TKey>
  concept HasSubscript = requires(TContainer& c, TKey const& k) { c[k]; } && !HasMapFind<TContainer, TKey>;

  template<typename TContainer, typename TKey>
  constexpr const auto& at(TContainer const& container, TKey const& key) noexcept
    requires(HasMapFind<TContainer, TKey>)
  {
    auto it = container.find(key);
    assert(it != container.end());
    return it->second;
  }

  template<typename TContainer, typename TKey>
  constexpr auto& at(TContainer& container, TKey const& key) noexcept
    requires(HasMapFind<TContainer, TKey>)
  {
    auto it = container.find(key);
    assert(it != container.end());
    return it->second;
  }

  template<typename TContainer, typename TKey>
  constexpr const auto& at(TContainer const& container, TKey const& key) noexcept
    requires(HasSubscript<TContainer, TKey>)
  {
    return container[key];
  }

  template<typename TContainer, typename TKey>
  constexpr auto& at(TContainer& container, TKey const& key) noexcept
    requires(HasSubscript<TContainer, TKey>)
  {
    return container[key];
  }

  template<typename TContainer, typename TKey>
  constexpr const auto& at(TContainer const& container, TKey const& key)
    requires(!HasMapFind<TContainer, TKey> && !HasSubscript<TContainer, TKey> && HasAt<TContainer, TKey>)
  {
    return container.at(key);
  }

  template<typename TContainer, typename TKey>
  constexpr auto& at(TContainer& container, TKey const& key)
    requires(!HasMapFind<TContainer, TKey> && !HasSubscript<TContainer, TKey> && HasAt<TContainer, TKey>)
  {
    return container.at(key);
  }

  template<typename TContainer, typename TKey, typename TValue>
  constexpr void set(TContainer& container, TKey key, TValue&& value) noexcept
  {
    container[key] = std::forward<TValue>(value);
  }

  template<typename TContainer, typename TValue>
  constexpr void insert(TContainer& container, TValue&& value)
  {
    if constexpr (requires { container.push_back(std::forward<TValue>(value)); })
    {
      container.push_back(std::forward<TValue>(value));
    }
    else if constexpr (requires { container.insert(std::forward<TValue>(value)); })
    {
      container.insert(std::forward<TValue>(value));
    }
    else
    {
      static_assert(sizeof(TContainer) == 0, "Insert: unsupported container type");
    }
  }

  template<typename TReturn = std::size_t>
  constexpr TReturn size(auto const& container) noexcept
  {
    return static_cast<TReturn>(container.size());
  }


  template<typename TReturn = std::size_t>
  constexpr TReturn size(auto beginIt, auto endIt) noexcept
  {
    return static_cast<TReturn>(std::distance(beginIt, endIt));
  }

  struct pair_hash
  {
    template<typename T>
    static constexpr void hash_combine(std::size_t& seed, T value) noexcept
    {
      seed ^= value + std::size_t{ 0x9e3779b9 } + (seed << std::size_t{ 6 }) + (seed >> std::size_t{ 2 });
    }

    template<typename T1, typename T2>
    constexpr std::size_t operator()(std::pair<T1, T2> const& pair) const noexcept
    {
      std::size_t seed = 0;
      hash_combine(seed, pair.first);
      hash_combine(seed, pair.second);
      return seed;
    }
  };

  template<typename TContainer, typename... TElement>
  concept HasEmplaceBack = requires(TContainer container, TElement&&... elements) { container.emplace_back(std::forward<TElement>(elements)...); };

  template<HasEmplaceBack TContainer, typename... TElement>
  constexpr void emplace(TContainer& container, TElement&&... element) noexcept
  {
    container.emplace_back(std::forward<TElement>(element)...);
  }

  template<typename TContainer, typename... TElement>
  concept HasEmplace = requires(TContainer container, TElement&&... elements) { container.emplace(std::forward<TElement>(elements)...); };

  template<HasEmplace TContainer, typename... TElement>
  constexpr void emplace(TContainer& container, TElement&&... element) noexcept
  {
    container.emplace(std::forward<TElement>(element)...);
  }


  template<HasEmplaceBack TContainer, typename TKey, typename TMappedType>
  constexpr void add(TContainer& container, TKey&& key, TMappedType&& mappedType) noexcept
  {
    if (static_cast<std::size_t>(key) >= container.size())
      container.resize(static_cast<std::size_t>(key) + 1);
    container[key] = std::forward<TMappedType>(mappedType);
  }

  template<HasEmplace TContainer, typename TKey, typename TMappedType>
  constexpr void add(TContainer& container, TKey&& key, TMappedType&& mappedType) noexcept
  {
    container[std::forward<TKey>(key)] = std::forward<TMappedType>(mappedType);
  }


  constexpr bool contains(auto const& container, auto const& element) noexcept
  {
    return container.contains(element);
  }

  constexpr void clear(auto& container) noexcept
  {
    container.clear();
  }

  template<typename T, std::integral TIndex>
  constexpr auto erase(std::vector<T>& container, TIndex index) noexcept
  {
    return container.erase(container.begin() + static_cast<std::size_t>(index));
  }

  template<typename TContainer, typename TKey>
    requires(requires(TContainer& c, TKey const& k) { c.erase(k); })
  constexpr auto erase(TContainer& container, TKey const& element) noexcept
  {
    return container.erase(element);
  }

  template<typename TContainer, typename TValue>
    requires(!requires(TContainer& c, TValue const& v) { c.extract(v); })
  constexpr void decrementKeys(TContainer& container, TValue const& element) noexcept
  {
    detail::erase(container, element);
  }

  template<typename TContainer, typename TValue>
    requires(requires(TContainer& c, TValue const& v) { c.extract(v); })
  constexpr void decrementKeys(TContainer& container, TValue const& element) noexcept
  {
    auto reverseMap = std::move(container);
    for (auto it = reverseMap.begin(); it != reverseMap.end();)
    {
      auto node = reverseMap.extract(it++);
      node.key() -= (element <= node.key());
      container.insert(std::move(node));
    }
  }

  // Indexable containers (std::array, std::vector, std::span)
  template<typename Container, typename Key>
    requires(
      requires(Container& c, Key k) { c[k]; } && !requires(Container& c, Key k) { c.find(k); })
  constexpr decltype(auto) get(Container& container, Key id) noexcept
  {
    return container[id];
  }

  template<typename Container, typename Key>
    requires(
      requires(const Container& c, Key k) { c[k]; } && !requires(const Container& c, Key k) { c.find(k); })
  constexpr decltype(auto) get(const Container& container, Key id) noexcept
  {
    return container[id];
  }

  template<typename Container, typename Key>
    requires requires(Container& c, Key k) { c.find(k); }
  constexpr decltype(auto) get(Container& container, const Key& id) noexcept
  {
    auto it = container.find(id);
    assert(it != container.end());
    return *it;
  }

  template<typename Container, typename Key>
    requires requires(const Container& c, Key k) { c.find(k); }
  constexpr decltype(auto) get(const Container& container, const Key& id) noexcept
  {
    auto it = container.find(id);
    assert(it != container.end());
    return *it;
  }


  template<typename Container, typename Key>
    requires(
      requires(Container& c, Key k) { c[k]; } && !requires(Container& c, Key k) { c.find(k); })
  constexpr decltype(auto) get_if(Container& container, Key id) noexcept
  {
    return std::size_t(id) < container.size() ? &container[id] : nullptr;
  }

  template<typename Container, typename Key>
    requires(
      requires(const Container& c, Key k) { c[k]; } && !requires(const Container& c, Key k) { c.find(k); })
  constexpr decltype(auto) get_if(const Container& container, Key id) noexcept
  {
    return std::size_t(id) < container.size() ? &container[id] : nullptr;
  }

  template<typename Container, typename Key>
    requires requires(Container& c, Key k) { c.find(k); }
  constexpr decltype(auto) get_if(Container& container, const Key& id) noexcept
  {
    auto it = container.find(id);
    return it != container.end() ? &it->second : nullptr;
  }

  template<typename Container, typename Key>
    requires requires(const Container& c, Key k) { c.find(k); }
  constexpr decltype(auto) get_if(const Container& container, const Key& id) noexcept
  {
    auto it = container.find(id);
    return it != container.end() ? &it->second : nullptr;
  }


  template<typename T, bool DOES_ORDER_MATTER>
  static std::pair<T, T> makePair(T a, T b) noexcept
  {
    if constexpr (DOES_ORDER_MATTER)
      return a < b ? std::pair<T, T>{ a, b } : std::pair<T, T>{ b, a };
    else
      return std::pair<T, T>{ a, b };
  }

  template<typename TContainer>
  void sortAndUnique(TContainer& c) noexcept
  {
    std::sort(c.begin(), c.end());
    c.erase(std::unique(c.begin(), c.end()), c.end());
  }

  template<typename TContainer>
  concept HasReserve = requires(TContainer container) { container.reserve(0); };

  template<HasReserve TContainer>
  constexpr void reserve(TContainer& c, std::size_t n) noexcept
  {
    c.reserve(n);
  };

  template<typename TContainer>
  constexpr void reserve(TContainer&, std::size_t) noexcept {};

  template<typename TContainer>
  concept HasResize = requires(TContainer container) { container.resize(0); };

  template<HasResize TContainer>
  constexpr void resize(TContainer& c, std::size_t n) noexcept
  {
    c.resize(n);
  };

  template<typename TContainer>
  constexpr void resize(TContainer&, std::size_t) noexcept {};

  template<uint8_t e, typename TOut = std::size_t>
  consteval TOut pow2_ce()
  {
    constexpr auto bitSize = sizeof(TOut) * CHAR_BIT;
    static_assert(e >= 0 && e < bitSize);
    return TOut{ 1 } << e;
  }

  template<typename TIn, typename TOut = std::size_t>
  constexpr TOut pow2(TIn e) noexcept
  {
    if constexpr (std::is_signed_v<TIn>)
      assert(e >= 0);
    assert(static_cast<std::size_t>(e) < (sizeof(TOut) * CHAR_BIT));
    return TOut{ 1 } << e;
  }

  constexpr void inplaceMerge(auto const& comparator, auto& entityIDs, std::size_t middleIndex) noexcept
  {
    auto const beginIt = entityIDs.begin();
    auto const middleIt = beginIt + middleIndex;
    auto const endIt = entityIDs.end();
    std::sort(middleIt, endIt, comparator);
    std::inplace_merge(beginIt, middleIt, endIt, comparator);
  }

  template<dim_t DIMENSION_NO, depth_t MAX_THEORETICAL_DEPTH_ID>
  static constexpr std::size_t EstimateNodeNumber(std::size_t elementNo, depth_t maxDepthID, std::size_t maxElementNo) noexcept
  {
    assert(maxElementNo > 0);
    assert(maxDepthID > 0);

    if (elementNo < 10)
      return 10;

    auto constexpr rMult = 1.5;
    constexpr depth_t bitSize = sizeof(std::size_t) * CHAR_BIT;
    if ((maxDepthID + 1) * DIMENSION_NO < bitSize)
    {
      auto const nMaxChild = detail::pow2(maxDepthID * DIMENSION_NO);
      auto const nElementInNode = elementNo / nMaxChild;
      if (nElementInNode > maxElementNo / 2)
        return nMaxChild;
    }

    auto const nElementInNodeAvg = static_cast<double>(elementNo) / static_cast<double>(maxElementNo);
    if (nElementInNodeAvg <= 1.0)
      return 10;

    auto const logVal = std::ceil((std::log2(nElementInNodeAvg) + 1.0) / static_cast<double>(DIMENSION_NO));
    auto const nDepthEstimated = std::min(maxDepthID, static_cast<depth_t>(std::max(0.0, logVal)));
    if (nDepthEstimated * DIMENSION_NO < bitSize)
      return static_cast<std::size_t>(1.05 * detail::pow2(nDepthEstimated * std::min<depth_t>(6, DIMENSION_NO)));

    return static_cast<std::size_t>(rMult * nElementInNodeAvg);
  }

  template<dim_t DIMENSION_NO, depth_t MAX_THEORETICAL_DEPTH_ID>
  static depth_t EstimateMaxDepth(std::size_t elementNo, std::size_t maxElementNo) noexcept
  {
    if (elementNo <= maxElementNo)
      return 2;

    auto const nLeaf = elementNo / maxElementNo;
    // nLeaf = (2^nDepth)^DIMENSION_NO
    return std::clamp(static_cast<depth_t>(std::log2(nLeaf) / static_cast<double>(DIMENSION_NO)), depth_t(2), MAX_THEORETICAL_DEPTH_ID);
  }

} // namespace OrthoTree::detail


#ifdef _MSC_VER
#pragma warning(pop)
#endif

#ifdef __clang__
#pragma clang diagnostic pop
#endif

#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif


namespace OrthoTree::Partitioning
{
  template<uint32_t kChunkBitSize>
  class flagset
  {
  private:
    using BucketIndexType = uint64_t;
    static constexpr std::size_t kBucketIndexBitSize = sizeof(BucketIndexType) * 8;
    static constexpr std::size_t kChunkNum = (kChunkBitSize + kBucketIndexBitSize - 1) / kBucketIndexBitSize;
    using Container = std::array<BucketIndexType, kChunkNum>;

    static_assert(kChunkBitSize > 0);

  public:
    class Iterator
    {
    public:
      constexpr Iterator(BucketIndexType const* chunks, uint32_t currentChunkIndex, BucketIndexType currentChunkState) noexcept
      : m_chunks(chunks)
      , m_currentChunkIndex(currentChunkIndex)
      , m_currentChunkState(currentChunkState)
      {
        AdvanceToValid();
      }

      constexpr uint32_t operator*() const noexcept
      {
        return m_currentChunkIndex * kBucketIndexBitSize + static_cast<uint32_t>(std::countr_zero(m_currentChunkState));
      }

      constexpr Iterator& operator++() noexcept
      {
        m_currentChunkState &= m_currentChunkState - 1; // clear lowest bit
        AdvanceToValid();
        return *this;
      }

      constexpr bool operator==(std::default_sentinel_t) const noexcept { return m_currentChunkIndex >= kChunkNum; }

    private:
      constexpr void AdvanceToValid() noexcept
      {
        while (!m_currentChunkState && ++m_currentChunkIndex < kChunkNum)
          m_currentChunkState = m_chunks[m_currentChunkIndex];
      }

      BucketIndexType const* m_chunks;
      uint32_t m_currentChunkIndex;
      BucketIndexType m_currentChunkState;
    };

    constexpr flagset() = default;

    constexpr Iterator begin() const noexcept { return Iterator(m_chunks.data(), 0, m_chunks[0]); }

    constexpr std::default_sentinel_t end() const noexcept { return {}; }

    constexpr void set(uint32_t bucketID) noexcept
    {
      auto const indexID = bucketID / kBucketIndexBitSize;
      auto const indexBit = bucketID - indexID * kBucketIndexBitSize;
      m_chunks[indexID] |= BucketIndexType(1) << indexBit;
    }

    constexpr std::size_t size() const noexcept
    {
      std::size_t bucketNum = 0;
      for (const auto bucketIndexChunk : m_chunks)
        bucketNum += std::popcount(bucketIndexChunk);

      return bucketNum;
    }

    constexpr void for_each(auto&& fn) const noexcept
    {
      for (std::size_t bucketIndexID = 0; bucketIndexID < kChunkNum; ++bucketIndexID)
      {
        auto bucketIndexChunk = m_chunks[bucketIndexID];
        while (bucketIndexChunk)
        {
          auto const bucketID = bucketIndexID * kBucketIndexBitSize + std::countr_zero(bucketIndexChunk);
          bucketIndexChunk &= bucketIndexChunk - 1;
          fn(bucketID);
        }
      }
    }

  private:
    Container m_chunks = {};
  };


  constexpr auto Quicksort3WayPartitionImpl(auto beginIt, auto endIt, auto const& accessor) noexcept
  {
    assert(detail::size(beginIt, endIt) > 1);

    auto lastIt = std::prev(endIt);
    auto midIt = beginIt + (lastIt - beginIt) / 2;
    if (accessor(*midIt) < accessor(*beginIt))
      std::iter_swap(midIt, beginIt);
    if (accessor(*lastIt) < accessor(*beginIt))
      std::iter_swap(lastIt, beginIt);
    if (accessor(*midIt) < accessor(*lastIt))
      std::iter_swap(midIt, lastIt);
    auto const v = accessor(*lastIt);

    auto i = beginIt;
    auto j = lastIt;

    // equal elements cursors
    auto p = beginIt; // elements equal to pivot from left
    auto q = lastIt;  // elements equal to pivot from right

    for (;;)
    {
      while (accessor(*i) < v)
        ++i;

      while (v < accessor(*(--j)))
        if (j == beginIt)
          break;

      if (i >= j)
        break;

      std::iter_swap(i, j);

      if (accessor(*i) == v)
      {
        std::iter_swap(p, i);
        ++p;
      }

      if (accessor(*j) == v)
      {
        --q;
        std::iter_swap(j, q);
      }

      ++i;
    }

    // Moving equal elements to center
    std::iter_swap(i, lastIt);

    auto left_ptr = i;
    for (auto k = beginIt; k < p; ++k)
    {
      if (left_ptr != beginIt)
      {
        --left_ptr;
        std::iter_swap(k, left_ptr);
      }
    }

    auto right_ptr = i;
    for (auto k = std::prev(lastIt); k >= q; --k)
    {
      ++right_ptr;
      std::iter_swap(k, right_ptr);
    }

    return std::pair{ left_ptr, std::next(right_ptr) };
  }

  // Bentley-McIlroy 3-way quicksort-based partitioning
  void Quicksort3WayPartition(auto beginIt, auto endIt, auto const& accessor, std::size_t maxClusterSize, auto& partitionEnds) noexcept
  {
    auto const elementNum = detail::size(beginIt, endIt);
    if (elementNum <= maxClusterSize)
    {
      partitionEnds.push_back(endIt);
      return;
    }

    auto const [midBeginIt, midEndIt] = Quicksort3WayPartitionImpl(beginIt, endIt, accessor);
    if (beginIt != midBeginIt)
      Quicksort3WayPartition(beginIt, midBeginIt, accessor, maxClusterSize, partitionEnds);
    partitionEnds.push_back(midEndIt);
    if (midEndIt != endIt)
      Quicksort3WayPartition(midEndIt, endIt, accessor, maxClusterSize, partitionEnds);
  }

  constexpr auto partition(auto first, auto last, auto&& p, auto&& spectate) noexcept
  {
    while (true)
    {
      while (first != last && p(*first))
      {
        spectate(*first);
        ++first;
      }

      if (first == last)
        return first;

      while (true)
      {
        if (first == --last)
          return first;

        if (p(*last))
          break;
      }

      spectate(*last);
      std::iter_swap(first, last);
      ++first;
    }
  }


  constexpr auto partition(auto first, auto last, auto&& p, auto&& spectateTrue, auto&& spectateFalse) noexcept
  {
    while (true)
    {
      while (first != last && p(*first))
      {
        spectateTrue(*first);
        ++first;
      }

      if (first == last)
        return first;

      while (true)
      {
        if (first == --last)
        {
          spectateFalse(*first);
          return first;
        }

        if (p(*last))
          break;

        spectateFalse(*last);
      }

      spectateTrue(*last);
      spectateFalse(*first);
      std::iter_swap(first, last);
      ++first;
    }
  }
} // namespace OrthoTree::Partitioning


namespace OrthoTree::detail
{
  // Generates a contiguous sequence of integral values:
  // [beginValue, beginValue + length)
  template<typename TValue>
  class SequenceView
  {
  public:
    using ValueType = TValue;
    using SizeType = std::size_t;

    class Iterator
    {
    public:
      using iterator_category = std::random_access_iterator_tag;
      using value_type = ValueType;
      using difference_type = std::ptrdiff_t;
      using pointer = void;
      using reference = ValueType;

      constexpr Iterator() = default;
      constexpr explicit Iterator(ValueType value)
      : m_value(value)
      {}

      constexpr ValueType operator*() const noexcept { return m_value; }

      constexpr Iterator& operator++() noexcept
      {
        ++m_value;
        return *this;
      }

      constexpr Iterator operator++(int) noexcept
      {
        Iterator tmp(*this);
        ++(*this);
        return tmp;
      }

      constexpr Iterator& operator--() noexcept
      {
        --m_value;
        return *this;
      }

      constexpr Iterator operator--(int) noexcept
      {
        Iterator tmp(*this);
        --(*this);
        return tmp;
      }

      constexpr Iterator& operator+=(difference_type n) noexcept
      {
        m_value += static_cast<ValueType>(n);
        return *this;
      }

      constexpr Iterator& operator-=(difference_type n) noexcept
      {
        m_value -= static_cast<ValueType>(n);
        return *this;
      }

      constexpr Iterator operator+(difference_type n) const noexcept { return Iterator(m_value + static_cast<ValueType>(n)); }
      friend constexpr Iterator operator+(difference_type n, Iterator it) noexcept { return it + n; }

      constexpr Iterator operator-(difference_type n) const noexcept { return Iterator(m_value - static_cast<ValueType>(n)); }

      constexpr difference_type operator-(Iterator const& other) const noexcept { return static_cast<difference_type>(m_value - other.m_value); }

      constexpr ValueType operator[](difference_type n) const noexcept { return m_value + static_cast<ValueType>(n); }

      constexpr bool operator==(Iterator const& other) const noexcept { return m_value == other.m_value; }
      constexpr bool operator!=(Iterator const& other) const noexcept { return m_value != other.m_value; }
      constexpr bool operator<(Iterator const& other) const noexcept { return m_value < other.m_value; }
      constexpr bool operator>(Iterator const& other) const noexcept { return m_value > other.m_value; }
      constexpr bool operator<=(Iterator const& other) const noexcept { return m_value <= other.m_value; }
      constexpr bool operator>=(Iterator const& other) const noexcept { return m_value >= other.m_value; }

    private:
      ValueType m_value = {};
    };

    constexpr SequenceView(ValueType beginValue, ValueType endValue) noexcept
    : m_beginValue(beginValue)
    , m_endValue(endValue)
    {}

    constexpr Iterator begin() const noexcept { return Iterator(m_beginValue); }
    constexpr Iterator end() const noexcept { return Iterator(m_endValue); }
    constexpr SizeType size() const noexcept { return m_endValue - m_beginValue; }
    constexpr bool empty() const noexcept { return size() == 0; }

  private:
    ValueType m_beginValue = {};
    ValueType m_endValue = {};
  };
} // namespace OrthoTree::detail


namespace OrthoTree::detail
{
  template<typename It1, typename It2>
  class proxy_reference
  {
  private:
    using T1 = typename std::iterator_traits<It1>::value_type;
    using T2 = typename std::iterator_traits<It2>::value_type;
    using R1 = typename std::iterator_traits<It1>::reference;
    using R2 = typename std::iterator_traits<It2>::reference;
    using value_type = std::pair<T1, T2>;
    using reference = std::pair<R1, R2>;

  private:
    constexpr proxy_reference() = default;

  public:
    constexpr proxy_reference(It1 it1, It2 it2) noexcept
    : m_it1(it1)
    , m_it2(it2)
    {}

    constexpr proxy_reference(const proxy_reference&) noexcept = default;
    constexpr proxy_reference(proxy_reference&&) noexcept = default;

    constexpr proxy_reference& operator=(const proxy_reference& right) noexcept
    {
      *m_it1 = *right.m_it1;
      *m_it2 = *right.m_it2;
      return *this;
    }

    constexpr proxy_reference& operator=(proxy_reference&& right) noexcept
    {
      *m_it1 = std::move(*right.m_it1);
      *m_it2 = std::move(*right.m_it2);
      return *this;
    }

    constexpr proxy_reference& operator=(const value_type& val) noexcept
    {
      *m_it1 = val.first;
      *m_it2 = val.second;
      return *this;
    }

    constexpr proxy_reference& operator=(value_type&& val) noexcept
    {
      *m_it1 = std::move(val.first);
      *m_it2 = std::move(val.second);
      return *this;
    }

    constexpr proxy_reference const& operator=(const proxy_reference& right) const noexcept
    {
      *m_it1 = *right.m_it1;
      *m_it2 = *right.m_it2;
      return *this;
    }

    constexpr proxy_reference const& operator=(proxy_reference&& right) const noexcept
    {
      *m_it1 = std::move(*right.m_it1);
      *m_it2 = std::move(*right.m_it2);
      return *this;
    }

    constexpr proxy_reference const& operator=(const value_type& val) const noexcept
    {
      *m_it1 = val.first;
      *m_it2 = val.second;
      return *this;
    }

    constexpr proxy_reference const& operator=(value_type&& val) const noexcept
    {
      *m_it1 = std::move(val.first);
      *m_it2 = std::move(val.second);
      return *this;
    }

    constexpr operator value_type() const& noexcept { return { *m_it1, *m_it2 }; }
    constexpr operator value_type() && noexcept { return { std::move(*m_it1), std::move(*m_it2) }; }

    constexpr R1 const GetFirst() const noexcept { return *m_it1; }
    constexpr R1 GetFirst() noexcept { return *m_it1; }
    constexpr R2 const GetSecond() const noexcept { return *m_it2; }
    constexpr R2 GetSecond() noexcept { return *m_it2; }

    friend constexpr void swap(proxy_reference left, proxy_reference right) noexcept
    {
      auto val1 = std::move(*left.m_it1);
      *left.m_it1 = std::move(*right.m_it1);
      *right.m_it1 = std::move(val1);

      auto val2 = std::move(*left.m_it2);
      *left.m_it2 = std::move(*right.m_it2);
      *right.m_it2 = std::move(val2);
    }

    // Tuple protocol for std::get compatibility
    template<std::size_t I>
    friend constexpr auto get(proxy_reference const& p) noexcept -> std::conditional_t<I == 0, R1, R2>
    {
      if constexpr (I == 0)
        return p.GetFirst();
      else
        return p.GetSecond();
    }
    template<std::size_t I>
    friend constexpr auto get(proxy_reference& p) noexcept -> std::conditional_t<I == 0, R1, R2>
    {
      if constexpr (I == 0)
        return p.GetFirst();
      else
        return p.GetSecond();
    }
    template<std::size_t I>
    friend constexpr auto get(proxy_reference&& p) noexcept -> std::conditional_t<I == 0, R1, R2>
    {
      if constexpr (I == 0)
        return p.GetFirst();
      else
        return p.GetSecond();
    }

  private:
    It1 m_it1;
    It2 m_it2;
  };

  template<typename It1, typename It2>
  class zip_iterator
  {
  public:
    using iterator_concept = std::random_access_iterator_tag;
    using iterator_category = std::random_access_iterator_tag;

    using difference_type = std::common_type_t<typename std::iterator_traits<It1>::difference_type, typename std::iterator_traits<It2>::difference_type>;
    using pointer = void;

    using reference = proxy_reference<It1, It2>;
    using value_type = std::pair<typename std::iterator_traits<It1>::value_type, typename std::iterator_traits<It2>::value_type>;

    constexpr zip_iterator() noexcept = default;
    constexpr zip_iterator(It1 it1, It2 it2) noexcept
    : it1_(it1)
    , it2_(it2)
    {}

    // constexpr reference operator*() noexcept { return reference(it1_, it2_); }
    constexpr auto operator*() const noexcept { return proxy_reference<It1, It2>{ it1_, it2_ }; }
    // constexpr reference operator*() const noexcept { return reference(it1_, it2_); }
    constexpr It1 GetFirst() const noexcept { return it1_; }
    constexpr It2 GetSecond() const noexcept { return it2_; }

    constexpr zip_iterator& operator++() noexcept
    {
      ++it1_;
      ++it2_;
      return *this;
    }

    constexpr zip_iterator operator++(int) noexcept
    {
      auto tmp = *this;
      ++(*this);
      return tmp;
    }

    constexpr zip_iterator& operator--() noexcept
    {
      --it1_;
      --it2_;
      return *this;
    }
    constexpr zip_iterator operator--(int) noexcept
    {
      auto tmp = *this;
      --(*this);
      return tmp;
    }

    constexpr zip_iterator& operator+=(difference_type n) noexcept
    {
      it1_ += n;
      it2_ += n;
      return *this;
    }
    constexpr zip_iterator& operator-=(difference_type n) noexcept
    {
      it1_ -= n;
      it2_ -= n;
      return *this;
    }

    constexpr zip_iterator operator+(difference_type n) const noexcept { return zip_iterator(it1_ + n, it2_ + n); }
    constexpr zip_iterator operator-(difference_type n) const noexcept { return zip_iterator(it1_ - n, it2_ - n); }
    constexpr difference_type operator-(const zip_iterator& other) const noexcept { return it1_ - other.it1_; }
    friend constexpr zip_iterator operator+(difference_type n, zip_iterator it) noexcept { return it + n; }

    constexpr reference operator[](difference_type n) noexcept { return *(*this + n); }
    constexpr reference operator[](difference_type n) const noexcept { return *(*this + n); }

    constexpr bool operator==(const zip_iterator& other) const noexcept { return it1_ == other.it1_; }
    constexpr bool operator!=(const zip_iterator& other) const noexcept { return !(*this == other); }
    constexpr bool operator<(const zip_iterator& other) const noexcept { return it1_ < other.it1_; }
    constexpr bool operator>(const zip_iterator& other) const noexcept { return it1_ > other.it1_; }
    constexpr bool operator<=(const zip_iterator& other) const noexcept { return it1_ <= other.it1_; }
    constexpr bool operator>=(const zip_iterator& other) const noexcept { return it1_ >= other.it1_; }
    // Required for std::iter_swap to work correctly with proxy_reference Without this, algorithms using move-based swap corrupt data because
    // proxy_reference is a reference type (points to data) not a value type.
    friend constexpr void iter_swap(zip_iterator const& left, zip_iterator const& right) noexcept
    {
      using std::swap;
      swap(*left.it1_, *right.it1_);
      swap(*left.it2_, *right.it2_);
    }
    // Required for algorithms that use iter_move (C++20 ranges)
    friend constexpr auto iter_move(zip_iterator const& it) noexcept
    {
      using T1 = typename std::iterator_traits<It1>::value_type;
      using T2 = typename std::iterator_traits<It2>::value_type;
      return std::pair<T1, T2>{ std::move(*it.it1_), std::move(*it.it2_) };
    }

  private:
    It1 it1_;
    It2 it2_;
  };


  template<typename T1, typename T2>
  class zip_view : public std::ranges::view_interface<zip_view<T1, T2>>
  {
  public:
    using It1 = typename T1::iterator;
    using It2 = typename T2::iterator;

    using iterator = zip_iterator<It1, It2>;
    using const_iterator = iterator;

    constexpr zip_view(T1& data1, T2& data2) noexcept
      requires(std::ranges::contiguous_range<T1> && std::ranges::contiguous_range<T2>)
    : m_data1(&data1)
    , m_data2(&data2)
    {
      assert(m_data1->size() == m_data2->size());
      assert(static_cast<void const*>(m_data1->data()) != static_cast<void const*>(m_data2->data()));

      // overlap is not allowed
      assert(
        std::less_equal<void const*>{}(m_data1->data() + m_data1->size(), m_data2->data()) ||
        std::less_equal<void const*>{}(m_data2->data() + m_data2->size(), m_data1->data()));
    }

    constexpr zip_view(const zip_view& other) noexcept
    : m_data1(other.m_data1)
    , m_data2(other.m_data2)
    {
      assert(m_data1->size() == m_data2->size());
    }

    constexpr zip_view(zip_view&& other) noexcept
    : m_data1(other.m_data1)
    , m_data2(other.m_data2)
    {
      assert(m_data1->size() == m_data2->size());
    }

    constexpr zip_view& operator=(const zip_view& other) noexcept
    {
      if (this != &other)
      {
        m_data1 = other.m_data1;
        m_data2 = other.m_data2;
        assert(m_data1->size() == m_data2->size());
      }
      return *this;
    }

    constexpr zip_view& operator=(zip_view&& other) noexcept
    {
      if (this != &other)
      {
        m_data1 = other.m_data1;
        m_data2 = other.m_data2;
        assert(m_data1->size() == m_data2->size());
      }
      return *this;
    }

    constexpr iterator begin() noexcept { return iterator(m_data1->begin(), m_data2->begin()); }
    constexpr const_iterator begin() const noexcept { return const_iterator(m_data1->begin(), m_data2->begin()); }

    constexpr iterator end() noexcept { return iterator(m_data1->end(), m_data2->end()); }
    constexpr const_iterator end() const noexcept { return const_iterator(m_data1->end(), m_data2->end()); }

    constexpr std::size_t size() const noexcept { return m_data1->size(); }

  private:
    T1* m_data1;
    T2* m_data2;
  };

  static_assert(std::ranges::random_access_range<zip_view<std::vector<int>, std::vector<int>>>);
  static_assert(std::ranges::sized_range<zip_view<std::vector<int>, std::vector<int>>>);

} // namespace OrthoTree::detail


namespace OrthoTree
{
  // Adapter concepts

  template<class TAdapter, dim_t DIMENSION_NO_, typename TVector, typename TBox, typename TRay, typename TPlane, typename TScalar, typename TFloatScalar>
  concept BaseGeometryAdapterConcept =
    // --- required nested types ---
    requires {
      typename TAdapter::Scalar;
      typename TAdapter::FloatScalar;
      typename TAdapter::Vector;
      typename TAdapter::Box;
      typename TAdapter::Ray;
      typename TAdapter::Plane;
    }

    // --- exact type bindings ---
    && std::same_as<typename TAdapter::Scalar, TScalar> && std::same_as<typename TAdapter::FloatScalar, TFloatScalar> &&
    std::same_as<typename TAdapter::Vector, TVector> && std::same_as<typename TAdapter::Box, TBox> && std::same_as<typename TAdapter::Ray, TRay> &&
    std::same_as<typename TAdapter::Plane, TPlane> &&
    std::is_floating_point_v<typename TAdapter::FloatScalar>

    // --- required static constexpr values ---
    &&
    requires {
      { TAdapter::DIMENSION_NO } -> std::convertible_to<dim_t>;
      { TAdapter::BASE_TOLERANCE } -> std::convertible_to<TFloatScalar>;
    } &&
    (TAdapter::DIMENSION_NO == DIMENSION_NO_)

    // --- point access ---
    &&
    requires(TVector& p, TVector const& cp, dim_t d, TScalar v) {
      { TAdapter::GetPointC(cp, d) } -> std::convertible_to<TScalar>;
      { TAdapter::SetPointC(p, d, v) } -> std::same_as<void>;
    }

    // --- box access ---
    &&
    requires(TBox& b, TBox const& cb, dim_t d, TScalar v) {
      { TAdapter::GetBoxMinC(cb, d) } -> std::convertible_to<TScalar>;
      { TAdapter::GetBoxMaxC(cb, d) } -> std::convertible_to<TScalar>;
      { TAdapter::SetBoxMinC(b, d, v) } -> std::same_as<void>;
      { TAdapter::SetBoxMaxC(b, d, v) } -> std::same_as<void>;
    }

    // --- ray access ---
    &&
    requires(TRay const& r) {
      { TAdapter::GetRayOrigin(r) } -> std::convertible_to<TVector>;
      { TAdapter::GetRayDirection(r) } -> std::convertible_to<TVector>;
    }

    // --- plane access ---
    && requires(TPlane const& p) {
         { TAdapter::GetPlaneNormal(p) } -> std::convertible_to<TVector>;
         { TAdapter::GetPlaneOrigoDistance(p) } -> std::convertible_to<TScalar>;
       };


  template<class TAdapter, dim_t DIMENSION_NO, typename TVector, typename TBox, typename TRay, typename TPlane, typename TScalar, typename TFloatScalar>
  concept GeometryAdapterConcept = requires {
    requires BaseGeometryAdapterConcept<TAdapter, DIMENSION_NO, TVector, TBox, TRay, TPlane, TScalar, TFloatScalar>;
  } && requires(TBox const& box, TVector const& point, TVector const& p2, TFloatScalar tolerance) {
    { TAdapter::ArePointsEqual(point, p2, tolerance) } -> std::convertible_to<bool>;
    { TAdapter::DoesBoxContainPoint(box, point, tolerance) } -> std::convertible_to<bool>;
  } && requires(TBox const& e1, TBox const& e2, bool e1_must_contain_e2, bool fOverlapPtTouchAllowed, TFloatScalar tolerance) {
    { TAdapter::AreBoxesEqual(e1, e2, tolerance) } -> std::convertible_to<bool>;
    { TAdapter::AreBoxesOverlapped(e1, e2, e1_must_contain_e2, fOverlapPtTouchAllowed, tolerance) } -> std::convertible_to<bool>;
  } && requires(TBox const& e1, TBox const& e2, TFloatScalar tolerance) {
    { TAdapter::AreBoxesOverlappedStrict(e1, e2, tolerance) } -> std::convertible_to<bool>;
  } && requires(TVector const& point, TScalar distanceOfOrigo, TVector const& planeNormal, TFloatScalar tolerance) {
    { TAdapter::GetPointPlaneRelation(point, distanceOfOrigo, planeNormal, tolerance) } -> std::convertible_to<PlaneRelation>;
    { TAdapter::IsNormalizedVector(planeNormal) } -> std::convertible_to<bool>;
  } && requires(TVector const& p1, TVector const& p2, TBox const& box, TFloatScalar tolerance) {
    { TAdapter::Distance(p1, p2) } -> std::convertible_to<TFloatScalar>;
    { TAdapter::MinMaxDistance(p1, box, tolerance) };
  };
} // namespace OrthoTree

namespace OrthoTree
{
  // Adapters

  // Provides basic accessor and mutator methods for generic geometric types (points, boxes, rays, planes).
  template<dim_t DIMENSION_NO_, typename TVector, typename TBox, typename TRay, typename TPlane, typename TScalar = double, typename TFloatScalar = double>
  struct GeneralBaseGeometryAdapter
  {
    using Scalar = TScalar;
    using FloatScalar = TFloatScalar;
    using Vector = TVector;
    using Box = TBox;
    using Ray = TRay;
    using Plane = TPlane;

    static constexpr dim_t DIMENSION_NO = DIMENSION_NO_;
    static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(100);
    static constexpr bool HAS_TRIVIAL_RAW_VECTOR = std::is_trivially_default_constructible_v<Vector> && sizeof(Vector) == sizeof(Scalar) * DIMENSION_NO;
    static constexpr bool HAS_TRIVIAL_RAW_BOX = std::is_trivially_default_constructible_v<Box> && sizeof(Box) == sizeof(Scalar) * DIMENSION_NO * 2;

    static constexpr Vector MakePoint() noexcept { return {}; };
    static constexpr Scalar GetPointC(Vector const& point, dim_t dimensionID) noexcept { return point[dimensionID]; }
    static constexpr void SetPointC(Vector& point, dim_t dimensionID, TScalar value) noexcept { point[dimensionID] = value; }

    static constexpr Box MakeBox() noexcept { return {}; };
    ORTHOTREE_FORCEINLINE static constexpr Box MakeBox(Vector const& minPoint, Vector const& maxPoint) noexcept
      requires requires { Box{ minPoint, maxPoint }; }
    {
      return Box{ minPoint, maxPoint };
    }
    ORTHOTREE_FORCEINLINE static constexpr Box MakeBoxInverted() noexcept
    {
      Box ext{};
      constexpr auto maxVal = std::numeric_limits<Scalar>::max();
      constexpr auto minVal = std::numeric_limits<Scalar>::lowest();
      detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
        ext.Min[dimensionID] = maxVal;
        ext.Max[dimensionID] = minVal;
      });
      return ext;
    }
    static constexpr Vector const& GetBoxMinPoint(Box const& box) noexcept { return box.Min; }
    static constexpr Scalar GetBoxMinC(Box const& box, dim_t dimensionID) noexcept { return box.Min[dimensionID]; }
    static constexpr Scalar GetBoxMaxC(Box const& box, dim_t dimensionID) noexcept { return box.Max[dimensionID]; }
    static constexpr void SetBoxMinC(Box& box, dim_t dimensionID, TScalar value) noexcept { box.Min[dimensionID] = value; }
    static constexpr void SetBoxMaxC(Box& box, dim_t dimensionID, TScalar value) noexcept { box.Max[dimensionID] = value; }

    static constexpr Vector const& GetRayDirection(Ray const& ray) noexcept { return ray.Direction; }
    static constexpr Vector const& GetRayOrigin(Ray const& ray) noexcept { return ray.Origin; }

    static constexpr Vector const& GetPlaneNormal(Plane const& plane) noexcept { return plane.Normal; }
    static constexpr Scalar GetPlaneOrigoDistance(Plane const& plane) noexcept { return plane.OrigoDistance; }
  };

  // Provides general vector/box/ray/plane operations based on a basic adapter interface.
  // Pass the derived adapter type as TDerived (CRTP) to let inherited operations dispatch to derived overrides (e.g., BLAS/SIMD optimizations).
  template<typename TBaseGeometryAdapter, typename TDerived = void>
  struct GeneralGeometryAdapter : TBaseGeometryAdapter
  {
    using Base = TBaseGeometryAdapter;
    using Self = std::conditional_t<std::is_void_v<TDerived>, GeneralGeometryAdapter, TDerived>;

    using Scalar = Base::Scalar;
    using FloatScalar = Base::FloatScalar;
    using Vector = Base::Vector;
    using Box = Base::Box;
    using Ray = Base::Ray;
    using Plane = Base::Plane;

    static constexpr dim_t DIMENSION_NO = Base::DIMENSION_NO;

    static_assert(BaseGeometryAdapterConcept<Base, DIMENSION_NO, Vector, Box, Ray, Plane, Scalar, FloatScalar>);

  private:
    static constexpr bool HasTrivialRawVectorV = []() consteval {
      if constexpr (requires { Base::HAS_TRIVIAL_RAW_VECTOR; })
        return Base::HAS_TRIVIAL_RAW_VECTOR && std::is_trivially_default_constructible_v<Vector>;
      else
        return false;
    }();

    static constexpr bool HasTrivialRawBoxV = []() consteval {
      if constexpr (requires { Base::HAS_TRIVIAL_RAW_BOX; })
        return Base::HAS_TRIVIAL_RAW_BOX && std::is_trivially_default_constructible_v<Box>;
      else
        return false;
    }();

    template<typename TFill>
    static constexpr Vector BuildPoint(TFill&& fill) noexcept
    {
      if constexpr (HasTrivialRawVectorV)
      {
        if (!std::is_constant_evaluated())
        {
          Vector point;
          fill(point);
          return point;
        }
      }
      auto point = MakePoint();
      fill(point);
      return point;
    }

    template<typename TFill>
    static constexpr Box BuildBox(TFill&& fill) noexcept
    {
      if constexpr (HasTrivialRawBoxV)
      {
        if (!std::is_constant_evaluated())
        {
          Box box;
          fill(box);
          return box;
        }
      }
      auto box = MakeBox();
      fill(box);
      return box;
    }

  public:
    static constexpr Vector MakePoint() noexcept
    {
      if constexpr (requires { Base::MakePoint(); })
        return Base::MakePoint();
      else
        return Vector{};
    }

    static constexpr Box MakeBox() noexcept
    {
      if constexpr (requires { Base::MakeBox(); })
        return Base::MakeBox();
      else
        return Box{};
    }

    ORTHOTREE_FORCEINLINE static constexpr Box MakeBox(Vector const& minPoint, Vector const& maxPoint) noexcept
    {
      if constexpr (requires { Base::MakeBox(minPoint, maxPoint); })
      {
        return Base::MakeBox(minPoint, maxPoint);
      }
      else
      {
        return BuildBox([&](Box& box) noexcept {
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            Base::SetBoxMinC(box, dimensionID, Base::GetPointC(minPoint, dimensionID));
            Base::SetBoxMaxC(box, dimensionID, Base::GetPointC(maxPoint, dimensionID));
          });
        });
      }
    }

    static constexpr Vector MakePointFilled(Scalar value) noexcept
    {
      return BuildPoint([&](Vector& point) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept { Base::SetPointC(point, dimensionID, value); });
      });
    }

    static constexpr bool AreBoxesEqualExact(Box const& a, Box const& b) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (Base::GetBoxMinC(a, dimensionID) != Base::GetBoxMinC(b, dimensionID) || Base::GetBoxMaxC(a, dimensionID) != Base::GetBoxMaxC(b, dimensionID))
          return false;
      }
      return true;
    }

    static constexpr bool AreBoxesEqual(Box const& boxL, Box const& boxR, FloatScalar tolerance) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (
          !(std::abs(static_cast<FloatScalar>(Base::GetBoxMinC(boxL, dimensionID)) - static_cast<FloatScalar>(Base::GetBoxMinC(boxR, dimensionID))) <=
            tolerance) ||
          !(std::abs(static_cast<FloatScalar>(Base::GetBoxMaxC(boxL, dimensionID)) - static_cast<FloatScalar>(Base::GetBoxMaxC(boxR, dimensionID))) <=
            tolerance))
          return false;
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr Vector Add(Vector const& ptL, Vector const& ptR) noexcept
    {
      return BuildPoint([&](Vector& point) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          Base::SetPointC(point, dimensionID, Base::GetPointC(ptL, dimensionID) + Base::GetPointC(ptR, dimensionID));
        });
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr Vector Subtract(Vector const& ptL, Vector const& ptR) noexcept
    {
      return BuildPoint([&](Vector& point) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          Base::SetPointC(point, dimensionID, Base::GetPointC(ptL, dimensionID) - Base::GetPointC(ptR, dimensionID));
        });
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr Vector Multiply(Vector const& v, FloatScalar scalar) noexcept
    {
      return BuildPoint([&](Vector& result) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          Base::SetPointC(result, dimensionID, static_cast<Scalar>(static_cast<FloatScalar>(Base::GetPointC(v, dimensionID)) * scalar));
        });
      });
    }

    static constexpr void MovePoint(Vector& v, Vector const& moveVector) noexcept
    {
      ORTHOTREE_LOOPIVDEP
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        Base::SetPointC(v, dimensionID, Base::GetPointC(v, dimensionID) + Base::GetPointC(moveVector, dimensionID));
    }

    static constexpr void MoveBox(Box& box, Vector const& moveVector) noexcept
    {
      ORTHOTREE_LOOPIVDEP
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        Base::SetBoxMinC(box, dimensionID, Base::GetBoxMinC(box, dimensionID) + Base::GetPointC(moveVector, dimensionID));
        Base::SetBoxMaxC(box, dimensionID, Base::GetBoxMaxC(box, dimensionID) + Base::GetPointC(moveVector, dimensionID));
      }
    }

    ORTHOTREE_FORCEINLINE static constexpr Box MakeBoxInverted() noexcept
    {
      if constexpr (requires { Base::MakeBoxInverted(); })
      {
        return Base::MakeBoxInverted();
      }
      else
      {
        constexpr auto maxVal = std::numeric_limits<Scalar>::max();
        constexpr auto minVal = std::numeric_limits<Scalar>::lowest();
        return BuildBox([&](Box& ext) noexcept {
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            Base::SetBoxMinC(ext, dimensionID, maxVal);
            Base::SetBoxMaxC(ext, dimensionID, minVal);
          });
        });
      }
    }

    static constexpr Box MakeBoxFromPoint(Vector const& point) noexcept
    {
      return BuildBox([&](Box& box) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          auto const v = Base::GetPointC(point, dimensionID);
          Base::SetBoxMinC(box, dimensionID, v);
          Base::SetBoxMaxC(box, dimensionID, v);
        });
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr decltype(auto) GetBoxMinPoint(Box const& box) noexcept
    {
      if constexpr (requires { Base::GetBoxMinPoint(box); })
      {
        return Base::GetBoxMinPoint(box);
      }
      else
      {
        return BuildPoint([&](Vector& minPoint) noexcept {
          detail::static_for<DIMENSION_NO>(
            [&](dim_t dimensionID) noexcept { Base::SetPointC(minPoint, dimensionID, Base::GetBoxMinC(box, dimensionID)); });
        });
      }
    }

    ORTHOTREE_FORCEINLINE static constexpr Vector GetBoxCenter(Box const& box) noexcept
    {
      return BuildPoint([&](Vector& center) noexcept {
        detail::static_for<DIMENSION_NO>(
          [&](dim_t dimensionID) noexcept { Base::SetPointC(center, dimensionID, static_cast<Scalar>(Self::GetBoxCenterC(box, dimensionID))); });
      });
    }

    static constexpr FloatScalar GetBoxCenterC(Box const& box, dim_t dimensionID) noexcept
    {
      return static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID)) * FloatScalar(0.5) +
             static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID)) * FloatScalar(0.5);
    }

    ORTHOTREE_FORCEINLINE static constexpr Vector GetBoxSize(Box const& box) noexcept
    {
      return BuildPoint([&](Vector& sizes) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          Base::SetPointC(sizes, dimensionID, Base::GetBoxMaxC(box, dimensionID) - Base::GetBoxMinC(box, dimensionID));
        });
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr void UniteBoxes(Box& target, Box const& other) noexcept
    {
      detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
        Base::SetBoxMinC(target, dimensionID, std::min(Base::GetBoxMinC(target, dimensionID), Base::GetBoxMinC(other, dimensionID)));
        Base::SetBoxMaxC(target, dimensionID, std::max(Base::GetBoxMaxC(target, dimensionID), Base::GetBoxMaxC(other, dimensionID)));
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr void UniteBoxWithPoint(Box& target, Vector const& point) noexcept
    {
      detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
        auto const p = Base::GetPointC(point, dimensionID);
        Base::SetBoxMinC(target, dimensionID, std::min(Base::GetBoxMinC(target, dimensionID), p));
        Base::SetBoxMaxC(target, dimensionID, std::max(Base::GetBoxMaxC(target, dimensionID), p));
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr Scalar Size2(Vector const& point) noexcept
    {
      auto d2 = Scalar{ 0 };
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const d = Base::GetPointC(point, dimensionID);
        d2 += d * d;
      }
      return d2;
    }

    // FloatScalar: the length of an integer vector is generally not an integer
    static constexpr FloatScalar Size(Vector const& point) noexcept { return std::sqrt(static_cast<FloatScalar>(Self::Size2(point))); }

    ORTHOTREE_FORCEINLINE static constexpr Scalar Dot(Vector const& ptL, Vector const& ptR) noexcept
    {
      auto value = Scalar{};
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        value += Base::GetPointC(ptL, dimensionID) * Base::GetPointC(ptR, dimensionID);

      return value;
    }

    ORTHOTREE_FORCEINLINE static constexpr Scalar Distance2(Vector const& ptL, Vector const& ptR) noexcept
    {
      auto d2 = Scalar{ 0 };
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const d = Base::GetPointC(ptL, dimensionID) - Base::GetPointC(ptR, dimensionID);
        d2 += d * d;
      }
      return d2;
    }

    // FloatScalar: the distance of integer points is generally not an integer
    static constexpr FloatScalar Distance(Vector const& ptL, Vector const& ptR) noexcept
    {
      return std::sqrt(static_cast<FloatScalar>(Self::Distance2(ptL, ptR)));
    }

    struct PointBoxMinMaxDistance
    {
      // Minimum possible distance from the query point to any object contained in the box.
      // If the point lies inside the box, this value is zero.
      FloatScalar min = {};

      // Maximum possible nearest-distance in the worst case.
      // Assumes an object inside the box is placed adversarially so as to maximize
      // its minimum distance to the query point (i.e. the worst-case nearest object).
      FloatScalar minMax = {};
    };
    static constexpr PointBoxMinMaxDistance MinMaxDistance2(Vector const& pt, Box const& box, FloatScalar tolerance) noexcept
    {
      // N. Roussopoulos, S. Kelley, F. Vincent - Nearest Neighbor Queries (1995) DOI.10.1145 / 223784.223794
      // MINMAXDIST

      // Squared distances are accumulated in Scalar, which is exact for integer scalars
      Scalar min2 = {};
      Scalar minMax2 = {};
      Scalar farthestInsideDistance2 = std::numeric_limits<Scalar>::max();
      Scalar largestMinMax2Difference = {};
      auto isInside = true;
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        const auto v = Base::GetPointC(pt, dimensionID);
        const auto minC = Base::GetBoxMinC(box, dimensionID);
        const auto maxC = Base::GetBoxMaxC(box, dimensionID);

        const auto minDist = v - minC;
        const auto maxDist = maxC - v;

        bool isInsideInComponent = (-tolerance <= minDist && -tolerance <= maxDist);
        isInside &= isInsideInComponent;

        auto minDist2 = minDist * minDist;
        auto maxDist2 = maxDist * maxDist;

        if (maxDist2 < minDist2)
          std::swap(minDist2, maxDist2);

        if (isInside)
          farthestInsideDistance2 = std::min(farthestInsideDistance2, maxDist2);

        if (!isInsideInComponent)
          min2 += minDist2;

        largestMinMax2Difference = std::max(largestMinMax2Difference, maxDist2 - minDist2);
        minMax2 += maxDist2;
      }

      if (isInside)
        return { FloatScalar{}, static_cast<FloatScalar>(farthestInsideDistance2) };

      return { static_cast<FloatScalar>(min2), static_cast<FloatScalar>(minMax2 - largestMinMax2Difference) };
    }

    static constexpr PointBoxMinMaxDistance MinMaxDistance(Vector const& pt, Box const& box, FloatScalar tolerance) noexcept
    {
      auto dist = Self::MinMaxDistance2(pt, box, tolerance);
      dist.min = std::sqrt(dist.min);
      dist.minMax = std::sqrt(dist.minMax);
      return dist;
    }

    static constexpr bool ArePointsEqual(Vector const& ptL, Vector const& ptR, FloatScalar tolerance) noexcept
    {
      return Self::Distance2(ptL, ptR) <= tolerance * tolerance;
    }

    static constexpr bool IsNormalizedVector(Vector const& normal) noexcept { return std::abs(Self::Size2(normal) - 1.0) < 0.000001; }

    ORTHOTREE_FORCEINLINE static constexpr bool DoesBoxContainPoint(Box const& box, Vector const& point, FloatScalar tolerance = Base::BASE_TOLERANCE) noexcept
    {
      if (tolerance != 0.0)
      {
        assert(tolerance > 0);
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          if (!(Base::GetBoxMinC(box, dimensionID) - tolerance < Base::GetPointC(point, dimensionID) &&
                Base::GetPointC(point, dimensionID) < Base::GetBoxMaxC(box, dimensionID) + tolerance))
            return false;
      }
      else
      {
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          if (!(Base::GetBoxMinC(box, dimensionID) <= Base::GetPointC(point, dimensionID) &&
                Base::GetPointC(point, dimensionID) <= Base::GetBoxMaxC(box, dimensionID)))
            return false;
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool DoesBoxContainPoint(
      Vector const& minPoint, Vector const& size, Vector const& point, FloatScalar tolerance = Base::BASE_TOLERANCE) noexcept
    {
      if (detail::isnan(tolerance))
        return false;

      if (tolerance != FloatScalar(0))
      {
        assert(tolerance > FloatScalar(0));
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const halfSize = static_cast<FloatScalar>(Base::GetPointC(size, dimensionID)) * FloatScalar(0.5);
          auto const pointDistance = std::abs(
            static_cast<FloatScalar>(Base::GetPointC(point, dimensionID)) - static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID)) - halfSize);
          if (!(pointDistance < halfSize + tolerance))
            return false;
        }
      }
      else
      {
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const halfSize = static_cast<FloatScalar>(Base::GetPointC(size, dimensionID)) * FloatScalar(0.5);
          auto const pointDistance = std::abs(
            static_cast<FloatScalar>(Base::GetPointC(point, dimensionID)) - static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID)) - halfSize);
          if (!(pointDistance <= halfSize))
            return false;
        }
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool DoesBoxContainBox(
      FloatScalar rangeMin, FloatScalar rangeMax, FloatScalar boxMin, FloatScalar boxMax, FloatScalar tolerance) noexcept
    {
      if (!(rangeMin - tolerance <= boxMin) || !(boxMin <= rangeMax + tolerance))
        return false;

      if (!(rangeMin - tolerance <= boxMax) || !(boxMax <= rangeMax + tolerance))
        return false;

      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool DoesBoxContainBox(Box const& range, Box const& box, FloatScalar tolerance = Base::BASE_TOLERANCE) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!DoesBoxContainBox(
              static_cast<FloatScalar>(Base::GetBoxMinC(range, dimensionID)),
              static_cast<FloatScalar>(Base::GetBoxMaxC(range, dimensionID)),
              static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID)),
              static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID)),
              tolerance))
        {
          return false;
        }
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool DoesBoxContainBox(
      Box const& range, Vector const& minPoint, Vector const& size, FloatScalar tolerance = Base::BASE_TOLERANCE) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const boxMin = static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID));
        auto const boxMax = boxMin + static_cast<FloatScalar>(Base::GetPointC(size, dimensionID));
        if (!DoesBoxContainBox(
              static_cast<FloatScalar>(Base::GetBoxMinC(range, dimensionID)),
              static_cast<FloatScalar>(Base::GetBoxMaxC(range, dimensionID)),
              boxMin,
              boxMax,
              tolerance))
        {
          return false;
        }
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool AreBoxesOverlappingStrict(Box const& a, Box const& b) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!(Base::GetBoxMinC(a, dimensionID) < Base::GetBoxMaxC(b, dimensionID)) || !(Base::GetBoxMinC(b, dimensionID) < Base::GetBoxMaxC(a, dimensionID)))
          return false;
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool AreBoxesOverlappingWithTolerance(Box const& a, Box const& b, FloatScalar tolerance) noexcept
    {
      if (tolerance >= FloatScalar(0))
        return Self::AreBoxesOverlappingStrict(a, b);
      if (detail::isnan(tolerance))
        return false;

      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const aMin = static_cast<FloatScalar>(Base::GetBoxMinC(a, dimensionID));
        auto const aMax = static_cast<FloatScalar>(Base::GetBoxMaxC(a, dimensionID));
        auto const bMin = static_cast<FloatScalar>(Base::GetBoxMinC(b, dimensionID));
        auto const bMax = static_cast<FloatScalar>(Base::GetBoxMaxC(b, dimensionID));
        if (!(aMin <= aMax) || !(bMin <= bMax))
          return false;
        if (!(aMin + tolerance < bMax) || !(bMin + tolerance < aMax))
          return false;
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool AreBoxesOverlappingByMinPoint(
      Vector const& minLhs, Vector const& sizeLhs, Vector const& minRhs, Vector const& sizeRhs, FloatScalar tolerance) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const lMin = static_cast<FloatScalar>(Base::GetPointC(minLhs, dimensionID));
        auto const rMin = static_cast<FloatScalar>(Base::GetPointC(minRhs, dimensionID));
        auto const maxLhs = lMin + static_cast<FloatScalar>(Base::GetPointC(sizeLhs, dimensionID));
        auto const maxRhs = rMin + static_cast<FloatScalar>(Base::GetPointC(sizeRhs, dimensionID));

        if (!(rMin - tolerance < maxLhs) || !(lMin - tolerance < maxRhs))
          return false;
      }
      return true;
    }

    static constexpr bool AreBoxesWithinDistance(Box const& a, Box const& b, FloatScalar maxDistance) noexcept
    {
      if (detail::isnan(maxDistance))
        return false;

      auto const tol = maxDistance > FloatScalar(0) ? maxDistance : FloatScalar(0);
      auto const tol2 = tol * tol;
      FloatScalar dist2 = {};
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const aMin = static_cast<FloatScalar>(Base::GetBoxMinC(a, dimensionID));
        auto const aMax = static_cast<FloatScalar>(Base::GetBoxMaxC(a, dimensionID));
        auto const bMin = static_cast<FloatScalar>(Base::GetBoxMinC(b, dimensionID));
        auto const bMax = static_cast<FloatScalar>(Base::GetBoxMaxC(b, dimensionID));
        if (!(aMin <= aMax) || !(bMin <= bMax))
          return false;

        auto const gap = std::max(aMin - bMax, bMin - aMax);
        if (gap > FloatScalar(0))
        {
          if (gap > tol)
            return false;
          dist2 += gap * gap;
        }
      }
      return dist2 <= tol2;
    }

    static constexpr bool IsPointWithinBoxDistance(Vector const& point, Box const& box, FloatScalar maxDistance) noexcept
    {
      if (detail::isnan(maxDistance))
        return false;

      auto const tol = maxDistance > FloatScalar(0) ? maxDistance : FloatScalar(0);
      auto const tol2 = tol * tol;
      FloatScalar dist2 = {};
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const bMin = static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID));
        auto const bMax = static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID));
        if (!(bMin <= bMax))
          return false;

        auto const p = static_cast<FloatScalar>(Base::GetPointC(point, dimensionID));
        if (detail::isnan(p))
          return false;

        auto const gap = std::max(bMin - p, p - bMax);
        if (gap > FloatScalar(0))
        {
          if (gap > tol)
            return false;
          dist2 += gap * gap;
        }
      }
      return dist2 <= tol2;
    }

    // Conservative rounding slack for boxes reconstructed from {minPoint, size} or nominal grid boundaries
    static constexpr Box InflateBoxForRounding(Box box) noexcept
    {
      constexpr auto relSlack = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(4);
      constexpr auto absSlack = static_cast<FloatScalar>(Base::BASE_TOLERANCE);
      constexpr auto maxVal = std::numeric_limits<FloatScalar>::max();
      auto const absC = [](FloatScalar v) noexcept {
        return v < FloatScalar(0) ? -v : v;
      };

      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const bMin = static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID));
        auto const bMax = static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID));
        if (!(bMin <= bMax) || bMin == maxVal)
          return box;

        auto const mag = std::max(absC(bMin), absC(bMax));
        auto const slack = std::max(absSlack, mag * relSlack);
        if (detail::isfinite(slack))
        {
          Base::SetBoxMinC(box, dimensionID, static_cast<Scalar>(bMin - slack));
          Base::SetBoxMaxC(box, dimensionID, static_cast<Scalar>(bMax + slack));
        }
      }
      return box;
    }

    static constexpr bool IsAlmostEqual(FloatScalar lhs, FloatScalar rhs, FloatScalar tolerance) noexcept { return std::abs(lhs - rhs) <= tolerance; }
    static constexpr bool IsLess(FloatScalar lhs, FloatScalar rhs, FloatScalar tolerance) noexcept { return lhs + tolerance < rhs; }
    static constexpr bool IsAlmostEqualS(Scalar lhs, Scalar rhs, FloatScalar tolerance) noexcept
    {
      return Self::IsAlmostEqual(FloatScalar(lhs), FloatScalar(rhs), tolerance);
    }
    static constexpr bool IsLessS(Scalar lhs, Scalar rhs, FloatScalar tolerance) noexcept
    {
      return Self::IsLess(FloatScalar(lhs), FloatScalar(rhs), tolerance);
    }

    enum class EBoxRelation
    {
      Overlapped = -1,
      Adjecent = 0,
      Separated = 1
    };
    static constexpr EBoxRelation GetBoxRelation(Box const& e1, Box const& e2, FloatScalar tolerance) noexcept
    {
      enum EBoxRelationCandidate : uint8_t
      {
        OverlappedC = 0x1,
        AdjecentC = 0x2,
        SeparatedC = 0x4
      };
      uint8_t rel = 0;

      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (
          Self::IsLessS(Base::GetBoxMinC(e1, dimensionID), Base::GetBoxMaxC(e2, dimensionID), tolerance) &&
          Self::IsLessS(Base::GetBoxMinC(e2, dimensionID), Base::GetBoxMaxC(e1, dimensionID), tolerance))
          rel |= EBoxRelationCandidate::OverlappedC;
        else if (
          Self::IsAlmostEqualS(Base::GetBoxMinC(e1, dimensionID), Base::GetBoxMaxC(e2, dimensionID), tolerance) ||
          Self::IsAlmostEqualS(Base::GetBoxMaxC(e1, dimensionID), Base::GetBoxMinC(e2, dimensionID), tolerance))
          rel |= EBoxRelationCandidate::AdjecentC;
        else
          return EBoxRelation::Separated;
      }

      return (rel & EBoxRelationCandidate::AdjecentC) ? EBoxRelation::Adjecent : EBoxRelation::Overlapped;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool AreBoxesOverlappedStrict(Box const& e1, Box const& e2, FloatScalar tolerance) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (
          !Self::IsLessS(Base::GetBoxMinC(e1, dimensionID), Base::GetBoxMaxC(e2, dimensionID), tolerance) ||
          !Self::IsLessS(Base::GetBoxMinC(e2, dimensionID), Base::GetBoxMaxC(e1, dimensionID), tolerance))
          return false;
      }

      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool AreBoxesOverlapped(
      Box const& e1, Box const& e2, bool e1_must_contain_e2 = true, bool fOverlapPtTouchAllowed = false, FloatScalar tolerance = Base::BASE_TOLERANCE) noexcept
    {
      if (e1_must_contain_e2)
      {
        return Self::DoesBoxContainBox(e1, e2, tolerance);
      }
      else
      {
        if (!fOverlapPtTouchAllowed)
          return Self::AreBoxesOverlappedStrict(e1, e2, tolerance);

        auto const rel = Self::GetBoxRelation(e1, e2, tolerance);
        return rel == EBoxRelation::Adjecent || rel == EBoxRelation::Overlapped;
      }
    }

    // Get point-Hyperplane relation (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    ORTHOTREE_FORCEINLINE static constexpr PlaneRelation GetPointPlaneRelation(
      Vector const& point, Scalar distanceOfOrigo, Vector const& planeNormal, FloatScalar tolerance) noexcept
    {
      assert(Self::IsNormalizedVector(planeNormal));

      auto const pointProjected = Self::Dot(planeNormal, point);
      if (detail::isnan(pointProjected) || detail::isnan(distanceOfOrigo) || detail::isnan(tolerance))
        return PlaneRelation::Negative;

      if (pointProjected < distanceOfOrigo - tolerance)
        return PlaneRelation::Negative;

      if (pointProjected > distanceOfOrigo + tolerance)
        return PlaneRelation::Positive;

      return PlaneRelation::Hit;
    }

    ORTHOTREE_FORCEINLINE static constexpr PlaneRelation GetBoxPlaneRelation(
      Vector const& minPoint, Vector const& size, FloatScalar distanceOfOrigo, Vector const& planeNormal, FloatScalar tolerance) noexcept
    {
      assert(Self::IsNormalizedVector(planeNormal));

      auto radiusProjected = FloatScalar(tolerance);
      auto centerDot = FloatScalar(0);
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const halfSize = static_cast<FloatScalar>(Base::GetPointC(size, dimensionID)) * FloatScalar(0.5);
        auto const center = static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID)) + halfSize;
        auto const n = static_cast<FloatScalar>(Base::GetPointC(planeNormal, dimensionID));
        radiusProjected += halfSize * std::abs(n);
        centerDot += center * n;
      }
      auto const centerProjected = centerDot - distanceOfOrigo;
      if (detail::isnan(centerProjected) || detail::isnan(radiusProjected))
        return PlaneRelation::Negative;

      if (centerProjected + radiusProjected < FloatScalar(0))
        return PlaneRelation::Negative;

      if (centerProjected - radiusProjected > FloatScalar(0))
        return PlaneRelation::Positive;

      return PlaneRelation::Hit;
    }

    ORTHOTREE_FORCEINLINE static constexpr PlaneRelation GetBoxPlaneRelation(
      Box const& box, FloatScalar distanceOfOrigo, Vector const& planeNormal, FloatScalar tolerance) noexcept
    {
      assert(Self::IsNormalizedVector(planeNormal));

      auto radiusProjected = FloatScalar(tolerance);
      auto centerDot = FloatScalar(0);
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const minC = static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID));
        auto const maxC = static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID));
        auto const halfSize = (maxC - minC) * FloatScalar(0.5);
        auto const center = minC + halfSize;
        auto const n = static_cast<FloatScalar>(Base::GetPointC(planeNormal, dimensionID));
        radiusProjected += halfSize * std::abs(n);
        centerDot += center * n;
      }
      auto const centerProjected = centerDot - distanceOfOrigo;
      if (detail::isnan(centerProjected) || detail::isnan(radiusProjected))
        return PlaneRelation::Negative;

      if (centerProjected + radiusProjected < FloatScalar(0))
        return PlaneRelation::Negative;

      if (centerProjected - radiusProjected > FloatScalar(0))
        return PlaneRelation::Positive;

      return PlaneRelation::Hit;
    }

    ORTHOTREE_FORCEINLINE static FloatScalar GetBoxWallDistance(
      Vector const& searchPoint, Vector const& minPoint, Vector const& size, bool isInsideConsideredAsZero) noexcept
    {
      std::array<FloatScalar, DIMENSION_NO> centerDistance{};
      std::array<FloatScalar, DIMENSION_NO> halfSize{};
      bool isInside = true;
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        halfSize[dimensionID] = static_cast<FloatScalar>(Base::GetPointC(size, dimensionID)) * FloatScalar(0.5);
        centerDistance[dimensionID] = std::abs(
          static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID)) + halfSize[dimensionID] -
          static_cast<FloatScalar>(Base::GetPointC(searchPoint, dimensionID)));
        isInside &= centerDistance[dimensionID] <= halfSize[dimensionID];
      }

      if (isInside)
      {
        if (isInsideConsideredAsZero)
          return FloatScalar{};

        auto minWallDistance = halfSize[0];
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          minWallDistance = std::min(minWallDistance, halfSize[dimensionID] - centerDistance[dimensionID]);
        return minWallDistance;
      }
      else
      {
        FloatScalar d2 = {};
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const d = std::max(FloatScalar{}, centerDistance[dimensionID] - halfSize[dimensionID]);
          d2 += d * d;
        }
        return std::sqrt(d2);
      }
    }

    static constexpr FloatScalar GetBoxExtentSum(Box const& box) noexcept
    {
      FloatScalar sum = {};
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        sum += static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID) - Base::GetBoxMinC(box, dimensionID));
      return sum;
    }

    static constexpr FloatScalar GetBoxVolume(Box const& range) noexcept
    {
      FloatScalar volume = FloatScalar(1);
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        volume *= static_cast<FloatScalar>(Base::GetBoxMaxC(range, dimensionID) - Base::GetBoxMinC(range, dimensionID));
      return volume;
    }

    static constexpr FloatScalar GetBoxSurfaceArea(Box const& range) noexcept
    {
      if constexpr (DIMENSION_NO == 2)
      {
        return (static_cast<FloatScalar>(Base::GetBoxMaxC(range, 0) - Base::GetBoxMinC(range, 0)) +
                static_cast<FloatScalar>(Base::GetBoxMaxC(range, 1) - Base::GetBoxMinC(range, 1))) *
               FloatScalar(2);
      }
      else if constexpr (DIMENSION_NO == 3)
      {
        auto const dx = static_cast<FloatScalar>(Base::GetBoxMaxC(range, 0) - Base::GetBoxMinC(range, 0));
        auto const dy = static_cast<FloatScalar>(Base::GetBoxMaxC(range, 1) - Base::GetBoxMinC(range, 1));
        auto const dz = static_cast<FloatScalar>(Base::GetBoxMaxC(range, 2) - Base::GetBoxMinC(range, 2));
        return (dx * dy + dy * dz + dz * dx) * FloatScalar(2);
      }
      else
      {
        FloatScalar surfaceArea = FloatScalar(0);
        detail::static_for<DIMENSION_NO>([&](auto dimensionID) {
          FloatScalar faceArea = FloatScalar(1);
          detail::static_for<DIMENSION_NO>([&](auto otherDimID) {
            if (otherDimID != dimensionID)
              faceArea *= static_cast<FloatScalar>(Base::GetBoxMaxC(range, otherDimID) - Base::GetBoxMinC(range, otherDimID));
          });
          surfaceArea += faceArea;
        });
        return surfaceArea * FloatScalar(2);
      }
    }

    class RayHitTester
    {
      using FloatVector = std::array<FloatScalar, DIMENSION_NO>;

    public:
      constexpr static std::optional<RayHitTester> Make(
        Vector const& origin, Vector const& normalizedDirection, FloatScalar minTolerance, FloatScalar toleranceIncrement) noexcept
      {
        if (detail::isnan(minTolerance) || detail::isnan(toleranceIncrement))
          return std::nullopt;

        if (!Self::IsNormalizedVector(normalizedDirection))
        {
          assert(false && "Normalized vector is required for Ray direction!");
          return std::nullopt;
        }

        auto boxPickTester = std::optional<RayHitTester>(std::in_place, RayHitTester{});
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          boxPickTester->m_origin[dimensionID] = static_cast<FloatScalar>(Base::GetPointC(origin, dimensionID));

        boxPickTester->m_minTolerance = minTolerance;
        boxPickTester->m_toleranceIncrement = toleranceIncrement;
        boxPickTester->m_hasTolerance = (minTolerance > FloatScalar(0)) || (toleranceIncrement > FloatScalar(0));

        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          boxPickTester->m_normalizedDirection[dimensionID] = static_cast<FloatScalar>(Base::GetPointC(normalizedDirection, dimensionID));
        });

        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const nd = static_cast<FloatScalar>(Base::GetPointC(normalizedDirection, dimensionID));
          auto const isNanCompnent = std::fabs(nd) < FloatScalar(2) * std::numeric_limits<FloatScalar>::epsilon();
          boxPickTester->m_inverseDirection[dimensionID] = isNanCompnent ? std::numeric_limits<FloatScalar>::quiet_NaN() : (FloatScalar(1) / nd);
          boxPickTester->m_signInfo.set(dimensionID, nd < 0);
          boxPickTester->m_isZeroDirection.set(dimensionID, isNanCompnent);
          boxPickTester->m_hasNaNComponent |= isNanCompnent;
        }

        return boxPickTester;
      }

      struct PickResult
      {
        FloatScalar enterDistance, exitDistance;
      };

      template<bool isConeToleranceConsidered = true>
      ORTHOTREE_FORCEINLINE constexpr std::optional<PickResult> Hit(Vector const& minPoint, Vector const& size) const noexcept
      {
        FloatVector minDifference, maxDifference;
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          auto const minC = static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID));
          minDifference[dimensionID] = minC - m_origin[dimensionID];
          maxDifference[dimensionID] = minC + static_cast<FloatScalar>(Base::GetPointC(size, dimensionID)) - m_origin[dimensionID];
        });

        return BoxHitTest<isConeToleranceConsidered>(minDifference, maxDifference);
      }

      template<bool isConeToleranceConsidered = true>
      ORTHOTREE_FORCEINLINE constexpr std::optional<PickResult> Hit(Box const& box) const noexcept
      {
        FloatVector minDifference, maxDifference;
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          minDifference[dimensionID] = static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID)) - m_origin[dimensionID];
          maxDifference[dimensionID] = static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID)) - m_origin[dimensionID];
        });

        return BoxHitTest<isConeToleranceConsidered>(minDifference, maxDifference);
      }

      template<bool isConeToleranceConsidered = true>
      constexpr std::optional<PickResult> Hit(Vector const& point) const noexcept
      {
        FloatVector v;
        detail::static_for<DIMENSION_NO>([&](dim_t d) noexcept { v[d] = static_cast<FloatScalar>(Base::GetPointC(point, d)) - m_origin[d]; });

        auto t = FloatScalar{};
        detail::static_for<DIMENSION_NO>([&](dim_t d) noexcept { t += v[d] * m_normalizedDirection[d]; });

        auto length2 = FloatScalar{};
        detail::static_for<DIMENSION_NO>([&](dim_t d) noexcept { length2 += v[d] * v[d]; });
        auto const dist2 = std::max(FloatScalar(0), length2 - t * t);

        FloatScalar currentTolerance;
        if constexpr (isConeToleranceConsidered)
        {
          currentTolerance = std::max(FloatScalar(0), t) * m_toleranceIncrement + m_minTolerance;
        }
        else
        {
          currentTolerance = m_minTolerance;
        }

        if (dist2 <= (currentTolerance * currentTolerance) && t >= -currentTolerance)
          return PickResult{ .enterDistance = std::max(FloatScalar(0), t - currentTolerance), .exitDistance = t + currentTolerance };

        return std::nullopt;
      }

    private:
      constexpr RayHitTester() = default;

      // Performance note: BoxHitTest is on the hottest per-node and per-entity path of RayIntersected*.
      // Keep zero-tolerance rays on the single-pass BoxHitTestNoTolerance path (avoiding the tCenter/tHalfExtent
      // projection and second slab loop, which caused a >2x regression when run unconditionally) and keep
      // ORTHOTREE_FORCEINLINE + hoisted !m_hasNaNComponent branches intact.
      template<bool isConeToleranceConsidered = true>
      ORTHOTREE_FORCEINLINE constexpr std::optional<PickResult> BoxHitTest(FloatVector const& minDifference, FloatVector const& maxDifference) const noexcept
      {
        if constexpr (!isConeToleranceConsidered)
        {
          return BoxHitTestNoTolerance(minDifference, maxDifference);
        }
        else
        {
          if (!m_hasTolerance)
            return BoxHitTestNoTolerance(minDifference, maxDifference);

          // plane distances
          std::array<FloatVector, 2> pd;
          auto rawEnter = -std::numeric_limits<FloatScalar>::max();
          auto rawExit = std::numeric_limits<FloatScalar>::max();

          if (!m_hasNaNComponent)
          {
            detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
              auto const invDir = m_inverseDirection[dimensionID];
              pd[0][dimensionID] = minDifference[dimensionID] * invDir;
              pd[1][dimensionID] = maxDifference[dimensionID] * invDir;
              rawEnter = std::max(rawEnter, pd[m_signInfo[dimensionID]][dimensionID]);
              rawExit = std::min(rawExit, pd[1 - m_signInfo[dimensionID]][dimensionID]);
            });
          }
          else
          {
            detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
              if (m_isZeroDirection.test(dimensionID))
                return;

              auto const invDir = m_inverseDirection[dimensionID];
              pd[0][dimensionID] = minDifference[dimensionID] * invDir;
              pd[1][dimensionID] = maxDifference[dimensionID] * invDir;
              rawEnter = std::max(rawEnter, pd[m_signInfo[dimensionID]][dimensionID]);
              rawExit = std::min(rawExit, pd[1 - m_signInfo[dimensionID]][dimensionID]);
            });
          }

          auto tCenter = FloatScalar{};
          auto tHalfExtent = FloatScalar{};
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            auto const n = m_normalizedDirection[dimensionID];
            tCenter += FloatScalar(0.5) * (minDifference[dimensionID] + maxDifference[dimensionID]) * n;
            tHalfExtent += FloatScalar(0.5) * (maxDifference[dimensionID] - minDifference[dimensionID]) * std::abs(n);
          });
          auto const tRef = std::max(FloatScalar(0), std::max(rawExit, tCenter));
          auto const exitTolerance = tRef * m_toleranceIncrement + m_minTolerance;

          auto const tMaxAlongRay = tCenter + tHalfExtent;
          if (!(tMaxAlongRay + FloatScalar(0.5) * exitTolerance > FloatScalar(0)))
            return std::nullopt;

          auto const epsSlack = FloatScalar(0.5) * std::max(FloatScalar(1), rawExit) * std::numeric_limits<FloatScalar>::epsilon();
          auto const lateralTol = std::max(exitTolerance, epsSlack);

          auto enterDistance = -std::numeric_limits<FloatScalar>::max();
          auto exitDistance = std::numeric_limits<FloatScalar>::max();
          if (!m_hasNaNComponent)
          {
            detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
              auto const slabTol = lateralTol * std::abs(m_inverseDirection[dimensionID]);
              enterDistance = std::max(enterDistance, pd[m_signInfo[dimensionID]][dimensionID] - slabTol);
              exitDistance = std::min(exitDistance, pd[1 - m_signInfo[dimensionID]][dimensionID] + slabTol);
            });
          }
          else
          {
            detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
              if (m_isZeroDirection.test(dimensionID))
                return;

              auto const slabTol = lateralTol * std::abs(m_inverseDirection[dimensionID]);
              enterDistance = std::max(enterDistance, pd[m_signInfo[dimensionID]][dimensionID] - slabTol);
              exitDistance = std::min(exitDistance, pd[1 - m_signInfo[dimensionID]][dimensionID] + slabTol);
            });
          }

          // Only real, ray-direction hit is allowed
          if (!(enterDistance < exitDistance) || !(exitDistance > FloatScalar(0)))
            return std::nullopt;

          // Ray origin inside the box case
          enterDistance = std::max(FloatScalar(0), enterDistance);

          // Handle zero direction components
          if (m_hasNaNComponent)
          {
            for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
            {
              if (!m_isZeroDirection.test(dimensionID))
                continue;

              if (!(minDifference[dimensionID] <= exitTolerance) || !(maxDifference[dimensionID] >= -exitTolerance))
                return std::nullopt;
            }
          }

          return PickResult{ .enterDistance = enterDistance, .exitDistance = exitDistance };
        }
      }

      // Fast single-pass slab test for zero-tolerance rays.
      // The negated comparisons (!(t0 < t1), !(lo <= rawEnter), !(hi >= rawExit)) intentionally propagate NaN
      // box coordinates into rawEnter/rawExit so NaN inputs fail closed at the final comparison with zero extra
      // per-axis isnan() checks (do not replace with std::min/std::max or add per-axis isnan loops).
      ORTHOTREE_FORCEINLINE constexpr std::optional<PickResult> BoxHitTestNoTolerance(
        FloatVector const& minDifference, FloatVector const& maxDifference) const noexcept
      {
        auto rawEnter = -std::numeric_limits<FloatScalar>::max();
        auto rawExit = std::numeric_limits<FloatScalar>::max();

        if (!m_hasNaNComponent)
        {
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            auto const invDir = m_inverseDirection[dimensionID];
            auto const t0 = minDifference[dimensionID] * invDir;
            auto const t1 = maxDifference[dimensionID] * invDir;
            auto const lo = (t0 < t1) ? t0 : t1;
            auto const hi = !(t0 < t1) ? t0 : t1;
            rawEnter = !(lo <= rawEnter) ? lo : rawEnter;
            rawExit = !(hi >= rawExit) ? hi : rawExit;
          });
        }
        else
        {
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            if (m_isZeroDirection.test(dimensionID))
              return;

            auto const invDir = m_inverseDirection[dimensionID];
            auto const t0 = minDifference[dimensionID] * invDir;
            auto const t1 = maxDifference[dimensionID] * invDir;
            auto const lo = (t0 < t1) ? t0 : t1;
            auto const hi = !(t0 < t1) ? t0 : t1;
            rawEnter = !(lo <= rawEnter) ? lo : rawEnter;
            rawExit = !(hi >= rawExit) ? hi : rawExit;
          });
        }

        // Numerical inaccuracies could cause false-miss (also handles flat zero-thickness AABBs)
        auto const exitTolerance = FloatScalar(0.5) * std::max(FloatScalar(1), rawExit) * std::numeric_limits<FloatScalar>::epsilon();
        auto const enterDistance = rawEnter - exitTolerance;
        auto const exitDistance = rawExit + exitTolerance;

        if (!(enterDistance < exitDistance) || !(exitDistance > FloatScalar(0)))
          return std::nullopt;

        if (m_hasNaNComponent)
        {
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            if (!m_isZeroDirection.test(dimensionID))
              continue;

            if (!(minDifference[dimensionID] <= exitTolerance) || !(maxDifference[dimensionID] >= -exitTolerance))
              return std::nullopt;
          }
        }

        return PickResult{ .enterDistance = std::max(FloatScalar(0), enterDistance), .exitDistance = exitDistance };
      }

    private:
      FloatVector m_origin;
      FloatVector m_inverseDirection;
      FloatVector m_normalizedDirection;
      FloatScalar m_minTolerance;
      FloatScalar m_toleranceIncrement;
      std::bitset<DIMENSION_NO> m_signInfo = {};
      std::bitset<DIMENSION_NO> m_isZeroDirection = {};
      bool m_hasNaNComponent = false;
      bool m_hasTolerance = false;
    };
  };


  template<dim_t DIMENSION_NO, typename TVector, typename TBox, typename TRay, typename TPlane, typename TScalar = double>
  using GeneralGeometryAdapterTemplate = GeneralGeometryAdapter<
    GeneralBaseGeometryAdapter<DIMENSION_NO, TVector, TBox, TRay, TPlane, TScalar, std::conditional_t<std::is_integral_v<TScalar>, float, TScalar>>>;

  template<dim_t DIMENSION_NO, typename TScalar = double>
  using VectorND = std::array<TScalar, DIMENSION_NO>;

  template<dim_t DIMENSION_NO, typename TScalar = double>
  using PointND = VectorND<DIMENSION_NO, TScalar>;

  template<dim_t DIMENSION_NO, typename TScalar = double>
  struct BoundingBoxND
  {
    VectorND<DIMENSION_NO, TScalar> Min;
    VectorND<DIMENSION_NO, TScalar> Max;
  };

  template<dim_t DIMENSION_NO, typename TScalar = double>
  struct RayND
  {
    VectorND<DIMENSION_NO, TScalar> Origin;
    VectorND<DIMENSION_NO, TScalar> Direction;
  };

  template<dim_t DIMENSION_NO, typename TScalar = double>
  struct PlaneND
  {
    TScalar OrigoDistance;
    VectorND<DIMENSION_NO, TScalar> Normal;
  };


  // Geometry aliases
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

  template<dim_t DIMENSION_NO, typename TScalar = BaseGeometryType>
  using GeneralGeometryAdapterND = GeneralGeometryAdapterTemplate<
    DIMENSION_NO,
    OrthoTree::VectorND<DIMENSION_NO, TScalar>,
    OrthoTree::BoundingBoxND<DIMENSION_NO, TScalar>,
    OrthoTree::RayND<DIMENSION_NO, TScalar>,
    OrthoTree::PlaneND<DIMENSION_NO, TScalar>,
    TScalar>;

  namespace detail
  {
    template<typename TAdapter>
    concept HasFloatGeometryAdapterOps = requires(
      typename TAdapter::Vector& v,
      typename TAdapter::Vector const& cv,
      typename TAdapter::Box& b,
      typename TAdapter::Box const& cb,
      typename TAdapter::FloatScalar s,
      bool flag) {
      typename TAdapter::RayHitTester;
      { TAdapter::MakePoint() } -> std::same_as<typename TAdapter::Vector>;
      { TAdapter::MakePointFilled(s) } -> std::same_as<typename TAdapter::Vector>;
      { TAdapter::MakeBox() } -> std::same_as<typename TAdapter::Box>;
      { TAdapter::MakeBox(cv, cv) } -> std::same_as<typename TAdapter::Box>;
      { TAdapter::MakeBoxInverted() } -> std::same_as<typename TAdapter::Box>;
      { TAdapter::Add(cv, cv) } -> std::same_as<typename TAdapter::Vector>;
      { TAdapter::Subtract(cv, cv) } -> std::same_as<typename TAdapter::Vector>;
      { TAdapter::Multiply(cv, s) } -> std::same_as<typename TAdapter::Vector>;
      { TAdapter::MovePoint(v, cv) } -> std::same_as<void>;
      { TAdapter::MoveBox(b, cv) } -> std::same_as<void>;
      { TAdapter::UniteBoxes(b, cb) } -> std::same_as<void>;
      { TAdapter::UniteBoxWithPoint(b, cv) } -> std::same_as<void>;
      { TAdapter::AreBoxesEqualExact(cb, cb) } -> std::convertible_to<bool>;
      { TAdapter::AreBoxesEqual(cb, cb, s) } -> std::convertible_to<bool>;
      { TAdapter::GetBoxMinPoint(cb) } -> std::convertible_to<typename TAdapter::Vector>;
      { TAdapter::GetBoxCenter(cb) } -> std::same_as<typename TAdapter::Vector>;
      { TAdapter::GetBoxSize(cb) } -> std::same_as<typename TAdapter::Vector>;
      { TAdapter::GetBoxExtentSum(cb) } -> std::convertible_to<typename TAdapter::FloatScalar>;
      { TAdapter::GetBoxVolume(cb) } -> std::convertible_to<typename TAdapter::FloatScalar>;
      { TAdapter::GetBoxSurfaceArea(cb) } -> std::convertible_to<typename TAdapter::FloatScalar>;
      { TAdapter::DoesBoxContainPoint(cv, cv, cv, s) } -> std::convertible_to<bool>;
      { TAdapter::DoesBoxContainBox(s, s, s, s, s) } -> std::convertible_to<bool>;
      { TAdapter::DoesBoxContainBox(cb, cb, s) } -> std::convertible_to<bool>;
      { TAdapter::DoesBoxContainBox(cb, cv, cv, s) } -> std::convertible_to<bool>;
      { TAdapter::AreBoxesOverlappingByMinPoint(cv, cv, cv, cv, s) } -> std::convertible_to<bool>;
      { TAdapter::AreBoxesOverlappingWithTolerance(cb, cb, s) } -> std::convertible_to<bool>;
      { TAdapter::AreBoxesWithinDistance(cb, cb, s) } -> std::convertible_to<bool>;
      { TAdapter::IsPointWithinBoxDistance(cv, cb, s) } -> std::convertible_to<bool>;
      { TAdapter::InflateBoxForRounding(cb) } -> std::same_as<typename TAdapter::Box>;
      { TAdapter::GetBoxPlaneRelation(cv, cv, s, cv, s) } -> std::convertible_to<PlaneRelation>;
      { TAdapter::GetBoxPlaneRelation(cb, s, cv, s) } -> std::convertible_to<PlaneRelation>;
      { TAdapter::GetBoxWallDistance(cv, cv, cv, flag) } -> std::convertible_to<typename TAdapter::FloatScalar>;
      { TAdapter::RayHitTester::Make(cv, cv, s, s) };
    };

    template<typename TGeometryAdapter>
    inline constexpr bool CanUseAsFloatGeometryAdapterV =
      std::is_floating_point_v<typename TGeometryAdapter::Scalar> &&
      std::is_same_v<typename TGeometryAdapter::Scalar, typename TGeometryAdapter::FloatScalar> &&
      std::is_default_constructible_v<typename TGeometryAdapter::Vector> && std::is_default_constructible_v<typename TGeometryAdapter::Box> &&
      std::is_copy_constructible_v<typename TGeometryAdapter::Vector> && std::is_copy_assignable_v<typename TGeometryAdapter::Vector> &&
      std::is_copy_constructible_v<typename TGeometryAdapter::Box> && std::is_copy_assignable_v<typename TGeometryAdapter::Box> &&
      std::is_trivially_copyable_v<typename TGeometryAdapter::Vector> && std::is_trivially_copyable_v<typename TGeometryAdapter::Box> &&
      HasFloatGeometryAdapterOps<TGeometryAdapter>;

    template<typename TGeometryAdapter>
    struct FloatGeometryAdapterResolver
    {
      using Type = std::conditional_t<
        CanUseAsFloatGeometryAdapterV<TGeometryAdapter>,
        TGeometryAdapter,
        GeneralGeometryAdapterND<TGeometryAdapter::DIMENSION_NO, typename TGeometryAdapter::FloatScalar>>;
    };

    template<typename TGeometryAdapter>
      requires requires { typename TGeometryAdapter::FloatGeometryAdapter; }
    struct FloatGeometryAdapterResolver<TGeometryAdapter>
    {
      using Type = typename TGeometryAdapter::FloatGeometryAdapter;
    };
  } // namespace detail

  template<typename TGeometryAdapter>
  using FloatGeometryAdapterOf = typename detail::FloatGeometryAdapterResolver<TGeometryAdapter>::Type;

  namespace detail
  {
    template<typename ToGA, typename FromGA>
    constexpr decltype(auto) ConvertPoint(typename FromGA::Vector const& point) noexcept
    {
      if constexpr (std::is_same_v<ToGA, FromGA>)
      {
        return (point);
      }
      else
      {
        using ToScalar = typename ToGA::Scalar;
        auto out = ToGA::MakePoint();
        detail::static_for<ToGA::DIMENSION_NO>([&](dim_t d) noexcept { ToGA::SetPointC(out, d, static_cast<ToScalar>(FromGA::GetPointC(point, d))); });
        return out;
      }
    }

    template<typename ToGA, typename FromGA>
    constexpr decltype(auto) ConvertBox(typename FromGA::Box const& box) noexcept
    {
      if constexpr (std::is_same_v<ToGA, FromGA>)
      {
        return (box);
      }
      else
      {
        using ToScalar = typename ToGA::Scalar;
        auto out = ToGA::MakeBox();
        detail::static_for<ToGA::DIMENSION_NO>([&](dim_t d) noexcept {
          ToGA::SetBoxMinC(out, d, static_cast<ToScalar>(FromGA::GetBoxMinC(box, d)));
          ToGA::SetBoxMaxC(out, d, static_cast<ToScalar>(FromGA::GetBoxMaxC(box, d)));
        });
        return out;
      }
    }

    template<typename ToGA, typename FromGA>
    constexpr typename ToGA::Box ConvertPointToBox(typename FromGA::Vector const& point) noexcept
    {
      using ToScalar = typename ToGA::Scalar;
      auto out = ToGA::MakeBox();
      detail::static_for<ToGA::DIMENSION_NO>([&](dim_t d) noexcept {
        auto const v = static_cast<ToScalar>(FromGA::GetPointC(point, d));
        ToGA::SetBoxMinC(out, d, v);
        ToGA::SetBoxMaxC(out, d, v);
      });
      return out;
    }

    template<typename ToGA, typename FromGA, typename TEntityGeometry>
    constexpr typename ToGA::Box ConvertEntityToBox(TEntityGeometry const& entityGeometry) noexcept
    {
      using EntityGeometry = std::remove_cvref_t<TEntityGeometry>;
      if constexpr (std::is_same_v<EntityGeometry, typename FromGA::Vector>)
        return ConvertPointToBox<ToGA, FromGA>(entityGeometry);
      else if constexpr (std::is_same_v<EntityGeometry, typename FromGA::Box>)
        return ConvertBox<ToGA, FromGA>(entityGeometry);
      else
        static_assert(sizeof(EntityGeometry) == 0, "Unsupported entity geometry type!");
    }

    template<typename ToGA, typename FromGA, typename TGeom>
    constexpr void UniteInBox(typename ToGA::Box& box, TGeom const& geom) noexcept
    {
      using Geom = std::remove_cvref_t<TGeom>;
      using ToScalar = typename ToGA::Scalar;
      if constexpr (std::is_same_v<Geom, typename ToGA::Box>)
      {
        ToGA::UniteBoxes(box, geom);
      }
      else if constexpr (std::is_same_v<Geom, typename ToGA::Vector>)
      {
        ToGA::UniteBoxWithPoint(box, geom);
      }
      else if constexpr (std::is_same_v<Geom, typename FromGA::Box>)
      {
        detail::static_for<ToGA::DIMENSION_NO>([&](dim_t d) noexcept {
          ToGA::SetBoxMinC(box, d, std::min(ToGA::GetBoxMinC(box, d), static_cast<ToScalar>(FromGA::GetBoxMinC(geom, d))));
          ToGA::SetBoxMaxC(box, d, std::max(ToGA::GetBoxMaxC(box, d), static_cast<ToScalar>(FromGA::GetBoxMaxC(geom, d))));
        });
      }
      else if constexpr (std::is_same_v<Geom, typename FromGA::Vector>)
      {
        detail::static_for<ToGA::DIMENSION_NO>([&](dim_t d) noexcept {
          auto const v = static_cast<ToScalar>(FromGA::GetPointC(geom, d));
          ToGA::SetBoxMinC(box, d, std::min(ToGA::GetBoxMinC(box, d), v));
          ToGA::SetBoxMaxC(box, d, std::max(ToGA::GetBoxMaxC(box, d), v));
        });
      }
      else
      {
        static_assert(sizeof(Geom) == 0, "Unsupported geometry type for UniteInBox!");
      }
    }
  } // namespace detail
} // namespace OrthoTree


// Optional third-party support
#if defined(CEREAL_CEREAL_HPP_)
#define ORTHOTREE_SERIALIZATION_CEREAL_ENABLED
#endif

#if defined(BOOST_SERIALIZATION_NVP_HPP)
#include <boost/serialization/nvp.hpp>
#define ORTHOTREE_SERIALIZATION_BOOST_ENABLED
#endif


#if defined(BOOST_ARCHIVE_DETAIL_INTERFACE_IARCHIVE_HPP) || defined(BOOST_ARCHIVE_DETAIL_INTERFACE_OARCHIVE_HPP)
#define ORTHOTREE_SERIALIZATION_BOOST_ARCHIVE_AVAILABLE
#endif

namespace cereal
{
  namespace detail
  {
    class OutputArchiveBase;
    class InputArchiveBase;
  } // namespace detail
} // namespace cereal

namespace boost
{
  namespace archive
  {
    namespace detail
    {
      template<class Archive>
      class interface_iarchive;

      template<class Archive>
      class interface_oarchive;
    } // namespace detail
  } // namespace archive
} // namespace boost

namespace OrthoTree
{
  // --- Versioning ---
  // Default version is 0.
  // Can be specialized for specific types or picked up from class members.
  template<typename T, typename = void>
  struct version
  {
    static constexpr uint32_t value = 0;
  };

  // Trait to pick up version from class if it exists
  template<typename T>
  struct version<T, std::void_t<decltype(T::SERIALIZED_VERSION_ID)>>
  {
    static constexpr uint32_t value = T::SERIALIZED_VERSION_ID;
  };

  template<typename T>
  inline constexpr uint32_t version_v = version<T>::value;


  // --- Archive Identification ---
  template<typename T>
  struct is_orthotree_archive : std::false_type
  {};

  template<typename T>
  inline constexpr bool is_orthotree_archive_v = is_orthotree_archive<T>::value;

  template<typename T>
  struct is_stl_serialization_enabled : std::false_type
  {};

  template<typename T>
  inline constexpr bool is_stl_serialization_enabled_v = is_stl_serialization_enabled<T>::value;


  namespace detail
  {
    template<typename T>
    struct is_cereal_archive
    : std::bool_constant<
        std::is_base_of_v<::cereal::detail::InputArchiveBase, std::decay_t<T>> || std::is_base_of_v<::cereal::detail::OutputArchiveBase, std::decay_t<T>>>
    {};

    template<typename T>
    inline constexpr bool is_cereal_archive_v = is_cereal_archive<T>::value;

#ifdef ORTHOTREE_SERIALIZATION_BOOST_ARCHIVE_AVAILABLE
    template<typename T>
    struct is_boost_archive : std::bool_constant<
                                std::is_base_of_v<::boost::archive::detail::interface_iarchive<std::decay_t<T>>, std::decay_t<T>> ||
                                std::is_base_of_v<::boost::archive::detail::interface_oarchive<std::decay_t<T>>, std::decay_t<T>>>
    {};
#else
    template<typename T>
    struct is_boost_archive : std::false_type
    {};
#endif

    template<typename T>
    inline constexpr bool is_boost_archive_v = is_boost_archive<T>::value;
  } // namespace detail


  // --- Factory for non-default constructible types ---
  template<typename TArchive, typename T>
  struct load_construct
  {
    static T load(TArchive& ar)
    {
      if constexpr (std::is_default_constructible_v<T>)
      {
        T val;
        ar & val;
        return val;
      }
      else
      {
        static_assert(std::is_default_constructible_v<T>, "Type T is not default constructible. Please specialize OrthoTree::load_construct for your type.");
        return T{};
      }
    }
  };

  // --- Archive Traits Helpers ---
  template<typename TArchive, typename = void>
  struct archive_traits
  {
    static bool is_loading(TArchive const& ar) { return ar.is_loading(); }
  };

  template<typename TArchive>
  struct archive_traits<TArchive, std::void_t<typename TArchive::is_loading>>
  {
    static bool is_loading(TArchive const&) { return TArchive::is_loading::value; }
  };

  template<typename TArchive>
  bool is_loading_archive(TArchive const& ar)
  {
    return archive_traits<TArchive>::is_loading(ar);
  }


  // --- NVP Identification ---
  template<typename T>
  struct is_nvp : std::false_type
  {};

  template<typename T>
  inline constexpr bool is_nvp_v = is_nvp<std::remove_cvref_t<T>>::value;


} // namespace OrthoTree


// Forward declarations to help the compiler parse the bridge with if constexpr
#ifndef ORTHOTREE_SERIALIZATION_CEREAL_ENABLED
namespace cereal
{
  template<class T>
  struct NameValuePair;
  template<class T>
  NameValuePair<T> make_nvp(const char*, T&);
  template<class T>
  struct SizeTag;
  template<class T>
  SizeTag<T> make_size_tag(T&);
} // namespace cereal
#endif

#ifndef ORTHOTREE_SERIALIZATION_BOOST_ENABLED
namespace boost
{
  namespace serialization
  {
    template<class T>
    class nvp;
    template<class T>
    const nvp<T> make_nvp(const char*, T&) noexcept;
  } // namespace serialization
} // namespace boost
#endif

namespace OrthoTree
{
  template<typename T>
  struct NameValuePair
  {
    const char* name;
    T& value;

    constexpr NameValuePair(const char* n, T& v) noexcept
    : name(n)
    , value(v)
    {}

    // Support for cereal NVP detection traits
    using cereal_nvp_tag = std::true_type;
  };

  template<typename T>
  struct is_nvp<NameValuePair<T>> : std::true_type
  {};

  template<typename T>
  struct is_nvp<::cereal::NameValuePair<T>> : std::true_type
  {};

  template<typename T>
  struct is_nvp<::boost::serialization::nvp<T>> : std::true_type
  {};

  template<typename T>
  constexpr NameValuePair<T> make_nvp(const char* name, T& value) noexcept
  {
    return NameValuePair<T>(name, value);
  }

  template<typename T>
  constexpr NameValuePair<const T> make_nvp(const char* name, const T& value) noexcept
  {
    return NameValuePair<const T>(name, value);
  }

  // --- Size Tag (signals archiver to enter array/sequence mode) ---

  template<typename T>
  struct SizeTag
  {
    T& value;
    constexpr SizeTag(T& v) noexcept
    : value(v)
    {}
  };

  template<typename T>
  constexpr SizeTag<T> make_size_tag(T& value) noexcept
  {
    return SizeTag<T>(value);
  }

  template<typename T>
  struct is_size_tag : std::false_type
  {};

  template<typename U>
  struct is_size_tag<SizeTag<U>> : std::true_type
  {};

  template<typename T>
  inline constexpr bool is_size_tag_v = is_size_tag<T>::value;

  namespace detail
  {
    template<typename T>
    constexpr auto get_nvp_name(T const& nvp) noexcept
    {
      if constexpr (is_nvp_v<T>)
      {
        if constexpr (requires { nvp.name(); })
          return nvp.name();
        else if constexpr (requires { nvp.name; })
          return nvp.name;
      }
    }

    // Defers checking of forward-declared third-party calls to instantiation
    template<typename T, typename TDependsOn>
    struct dependent_type
    {
      using type = T;
    };

    template<typename T>
    constexpr decltype(auto) get_nvp_value(T& nvp) noexcept
    {
      if constexpr (is_nvp_v<T>)
      {
        if constexpr (requires { nvp.value(); })
          return nvp.value();
        else if constexpr (requires { nvp.value; })
          return (nvp.value);
      }
    }
  } // namespace detail


#ifndef ORTHOTREE_NVP
#define ORTHOTREE_NVP(member) ::OrthoTree::make_nvp(#member, member)
#endif

#ifndef ORTHOTREE_NVP_M
#define ORTHOTREE_NVP_M(obj, member) ::OrthoTree::make_nvp(#member, obj.member)
#endif

#ifndef ORTHOTREE_NVP_INT
#define ORTHOTREE_NVP_INT(member) ::OrthoTree::make_nvp(#member, this->member)
#endif


  // Generic bridge for other archivers (not for OrthoTree archives — they have member operator&)
  template<typename TArchive, typename T>
    requires(!is_orthotree_archive_v<TArchive>)
  auto operator&(TArchive& ar, NameValuePair<T> nvp) -> decltype(ar(detail::get_nvp_value(nvp)), ar)
  {
    if constexpr (detail::is_cereal_archive_v<TArchive>)
    {
      // Bridge to cereal NVP
      auto&& val = detail::get_nvp_value(nvp);
      if constexpr (is_size_tag_v<std::decay_t<decltype(val)>>)
      {
        ar(::cereal::make_nvp(detail::get_nvp_name(nvp), ::cereal::make_size_tag(val.value)));
      }
      else
      {
        ar(::cereal::make_nvp(detail::get_nvp_name(nvp), val));
      }
    }
    else if constexpr (detail::is_boost_archive_v<TArchive>)
    {
      // Bridge to boost NVP
      ar(::boost::serialization::make_nvp(detail::get_nvp_name(nvp), detail::get_nvp_value(nvp)));
    }
    else
    {
      // Fallback for any other archive that supports operator()
      ar(detail::get_nvp_value(nvp));
    }
    return ar;
  }

  template<typename TArchive, typename T>
    requires(!is_orthotree_archive_v<TArchive>)
  auto operator&(TArchive& ar, SizeTag<T> tag) -> decltype(ar(tag.value), ar)
  {
    if constexpr (detail::is_cereal_archive_v<TArchive>)
    {
      using CerealSize = typename detail::dependent_type<std::size_t, TArchive>::type;
      CerealSize cerealSize = static_cast<CerealSize>(tag.value);
      ar(::cereal::make_size_tag(cerealSize));
      tag.value = static_cast<T>(cerealSize);
    }
    else
    {
      ar(tag.value);
    }
    return ar;
  }

  // Generic bridge for archives that use operator() (like cereal/boost)
  // Note: !requires(ar & t) would cause recursive constraint satisfaction on GCC,
  // so we use !is_orthotree_archive_v which is equivalent (orthotree archives
  // have member operator& so they never need this bridge).
  template<typename TArchive, typename T>
    requires(!is_orthotree_archive_v<TArchive> && requires(TArchive& ar, T& t) { ar(t); })
  TArchive& operator&(TArchive& ar, T& t)
  {
    ar(t);
    return ar;
  }

} // namespace OrthoTree


namespace OrthoTree::detail
{

  template<typename TGeometryAdapter>
  class GridSpaceIndexing
  {
  public:
    using GA = TGeometryAdapter;
    using FloatGA = FloatGeometryAdapterOf<GA>;
    using FloatScalar = typename FloatGA::FloatScalar;
    using FloatVector = typename FloatGA::Vector;
    using FloatBox = typename FloatGA::Box;

    static constexpr dim_t DIMENSION_NO = GA::DIMENSION_NO;

    template<typename T>
    using DimArray = std::array<T, DIMENSION_NO>;

    // Grid cell identification type
    using GridPosition = DimArray<GridID>;

    // Min-max grid ID pairs
    using GridRange = std::array<GridPosition, 2>;

  public:
    constexpr GridSpaceIndexing() = default;

    constexpr GridSpaceIndexing(depth_t maxDepthID, FloatBox const& boxSpace) noexcept
    : m_maxRasterResolution(detail::pow2<depth_t, GridID>(maxDepthID))
    , m_maxRasterID(m_maxRasterResolution - 1)
    , m_boxSpace(boxSpace)
    {
      if constexpr (std::is_same_v<FloatScalar, float>)
      {
        if (maxDepthID >= 16)
          m_rasterization = ForcedDoubleRasterizationFactors{};
        else
          m_rasterization = NativeRasterizationFactors{};
      }
      else
      {
        m_rasterization = NativeRasterizationFactors{};
      }

      std::visit(
        [&](auto& rasterization) {
          using RasterizationType = std::decay_t<decltype(rasterization)>;
          using RasterizationFloat = typename RasterizationType::Float;

          auto& [sizeInDimensions, rasterizerFactors, derasterizerFactors] = rasterization;

          auto const subDivisionNoFactor = RasterizationFloat(m_maxRasterResolution);
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            auto const dimSize = FloatGA::GetBoxMaxC(m_boxSpace, dimensionID) - FloatGA::GetBoxMinC(m_boxSpace, dimensionID);
            FloatGA::SetPointC(m_sizeInDimensions, dimensionID, dimSize);
            sizeInDimensions[dimensionID] = RasterizationFloat(dimSize);

            derasterizerFactors[dimensionID] = sizeInDimensions[dimensionID] / subDivisionNoFactor;
            auto const isFlat = sizeInDimensions[dimensionID] == 0;
            rasterizerFactors[dimensionID] = isFlat ? RasterizationFloat(1) : (subDivisionNoFactor / sizeInDimensions[dimensionID]);
          }
        },
        m_rasterization);

      m_volumeOfOverallSpace = FloatGA::GetBoxVolume(m_boxSpace);
    }

    constexpr GridSpaceIndexing(depth_t maxDepthID, typename GA::Box const& boxSpace) noexcept
      requires(!std::is_same_v<FloatGA, GA>)
    : GridSpaceIndexing(maxDepthID, ConvertBox<FloatGA, GA>(boxSpace))
    {}

  private:
    static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

    template<typename TArchive, typename TGA>
    friend void serialize(TArchive& ar, GridSpaceIndexing<TGA>& grid);

  public:
    constexpr FloatVector GetMinPoint() const noexcept { return FloatGA::GetBoxMinPoint(m_boxSpace); }

    constexpr FloatVector const& GetSize() const noexcept { return m_sizeInDimensions; }

    constexpr FloatScalar GetVolume() const noexcept { return m_volumeOfOverallSpace; }

    constexpr FloatBox const& GetBoxSpace() const noexcept { return m_boxSpace; }

    constexpr void Move(typename GA::Vector const& moveVector) noexcept { FloatGA::MoveBox(m_boxSpace, ConvertPoint<FloatGA, GA>(moveVector)); }

    constexpr GridID GetResolution() const noexcept { return m_maxRasterResolution; }

    constexpr FloatVector CalculateGridCellCenter(DimArray<GridID>&& gridID, depth_t&& centerLevel) const noexcept
    {
      return std::visit(
        [&](auto& rasterization) {
          using RasterizationType = std::decay_t<decltype(rasterization)>;
          using RasterizationFloat = typename RasterizationType::Float;
          auto& [sizeInDimensions, rasterizerFactors, derasterizerFactors] = rasterization;

          auto const halfGrid = RasterizationFloat(detail::pow2(centerLevel)) * RasterizationFloat(0.5);

          FloatVector center = FloatGA::MakePoint();
          detail::static_for<GA::DIMENSION_NO>([&](auto dimensionID) {
            FloatGA::SetPointC(
              center,
              dimensionID,
              FloatScalar((RasterizationFloat(gridID[dimensionID]) + halfGrid) * derasterizerFactors[dimensionID]) +
                FloatGA::GetBoxMinC(m_boxSpace, dimensionID));
          });

          return center;
        },
        m_rasterization);
    }

    constexpr DimArray<GridID> GetPointGridID(GA::Vector const& point) const noexcept
    {
      return std::visit(
        [&](auto& rasterization) {
          using RasterizationType = std::decay_t<decltype(rasterization)>;
          using RasterizationFloat = typename RasterizationType::Float;

          auto& [sizeInDimensions, rasterizerFactors, derasterizerFactors] = rasterization;

          auto gridIDs = DimArray<GridID>{};
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            auto pointComponent = FloatScalar(GA::GetPointC(point, dimensionID)) - FloatGA::GetBoxMinC(m_boxSpace, dimensionID);
            if (!(pointComponent >= -GA::BASE_TOLERANCE && pointComponent <= sizeInDimensions[dimensionID] + GA::BASE_TOLERANCE))
            {
              gridIDs[0] = INVALID_GRIDID;
              return gridIDs;
            }

            if (pointComponent <= 0)
              gridIDs[dimensionID] = 0;
            else
            {
              auto const rasterID = GridID(RasterizationFloat(pointComponent) * rasterizerFactors[dimensionID]);
              gridIDs[dimensionID] = std::min<GridID>(m_maxRasterID, rasterID);
            }
          }
          return gridIDs;
        },
        m_rasterization);
    }

    constexpr std::array<DimArray<GridID>, 2> GetBoxGridID(GA::Box const& box) const noexcept
    {
      return std::visit(
        [&](auto& rasterization) {
          using RasterizationType = std::decay_t<decltype(rasterization)>;
          using RasterizationFloat = typename RasterizationType::Float;

          auto constexpr zero = RasterizationFloat{};
          auto const maxRasterResolutionF = RasterizationFloat(m_maxRasterResolution);
          auto const maxRasterIDF = RasterizationFloat(m_maxRasterID);

          auto& [sizeInDimensions, rasterizerFactors, derasterizerFactors] = rasterization;

          std::array<DimArray<GridID>, 2> gridID;
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            auto const boxMin = FloatScalar(GA::GetBoxMinC(box, dimensionID)) - FloatGA::GetBoxMinC(m_boxSpace, dimensionID);
            auto const boxMax = FloatScalar(GA::GetBoxMaxC(box, dimensionID)) - FloatGA::GetBoxMinC(m_boxSpace, dimensionID);

            if (!(boxMin >= -GA::BASE_TOLERANCE && boxMax <= FloatGA::GetPointC(m_sizeInDimensions, dimensionID) + GA::BASE_TOLERANCE))
            {
              gridID[0][0] = INVALID_GRIDID;
              return gridID;
            }

            assert(boxMin <= boxMax && "Wrong bounding box. Input error.");
            auto const minComponentRasterID = RasterizationFloat(boxMin) * rasterizerFactors[dimensionID];
            auto const maxComponentRasterID = RasterizationFloat(boxMax) * rasterizerFactors[dimensionID];

            gridID[0][dimensionID] = static_cast<GridID>(std::clamp(minComponentRasterID, zero, maxRasterIDF));
            gridID[1][dimensionID] = static_cast<GridID>(std::clamp(maxComponentRasterID, zero, maxRasterResolutionF));

            if ((gridID[0][dimensionID] != gridID[1][dimensionID] && std::floor(maxComponentRasterID) == maxComponentRasterID) || gridID[1][dimensionID] >= m_maxRasterResolution)
            {
              --gridID[1][dimensionID];
            }

            assert(gridID[0][dimensionID] < m_maxRasterResolution);
            assert(gridID[1][dimensionID] < m_maxRasterResolution);
          }
          return gridID;
        },
        m_rasterization);
    }

    template<double LOOSE_FACTOR>
    constexpr std::pair<GridPosition, depth_t> GetLooseBoxGridData(GA::Box const& box) const noexcept
    {
      auto const& boxF = ConvertBox<FloatGA, GA>(box);
      if (!FloatGA::DoesBoxContainBox(m_boxSpace, boxF, GA::BASE_TOLERANCE))
        return { GridPosition{ INVALID_GRIDID }, 0 };

      auto const boxCenter = FloatGA::GetBoxCenter(boxF);
      auto const boxSize = FloatGA::GetBoxSize(boxF);
      return std::visit(
        [&](auto& rasterization) -> std::pair<GridPosition, depth_t> {
          using RasterizationType = std::decay_t<decltype(rasterization)>;
          using RasterizationFloat = typename RasterizationType::Float;

          auto& [sizeInDimensions, rasterizerFactors, derasterizerFactors] = rasterization;

          GridPosition boxCenterGrid;
          static_for<DIMENSION_NO>([&](auto dimensionID) noexcept {
            auto const centerCoord = RasterizationFloat(FloatGA::GetPointC(boxCenter, dimensionID) - FloatGA::GetBoxMinC(m_boxSpace, dimensionID)) *
                                     rasterizerFactors[dimensionID];
            boxCenterGrid[dimensionID] = static_cast<GridID>(std::clamp(centerCoord, RasterizationFloat(0), RasterizationFloat(m_maxRasterID)));
          });

          auto maxRelativeSize = RasterizationFloat{};
          static_for<DIMENSION_NO>([&](auto dimensionID) noexcept {
            maxRelativeSize = std::max(maxRelativeSize, RasterizationFloat(FloatGA::GetPointC(boxSize, dimensionID)) * rasterizerFactors[dimensionID]);
          });

          GridID maxRelativeGridSize = GridID(std::ceil(maxRelativeSize));
          if (maxRelativeGridSize == 0)
            return { boxCenterGrid, 0 };

          depth_t const maxDepthID = static_cast<depth_t>(std::countr_zero(m_maxRasterResolution));
          depth_t levelID = std::min<depth_t>(maxDepthID, static_cast<depth_t>(std::bit_width(maxRelativeGridSize - 1)));
          assert(levelID <= maxDepthID);

          // depth calculation
          if constexpr (LOOSE_FACTOR != 2.0)
          {
            while (levelID < maxDepthID)
            {
              auto const cellGridSize = GridID(1) << levelID;
              bool isContained = true;
              static_for<DIMENSION_NO>([&](auto dimensionID) noexcept {
                if (!isContained)
                  return;

                auto const cellGridMin = (boxCenterGrid[dimensionID] / cellGridSize) * cellGridSize;

                auto const cellGridCenter = RasterizationFloat(cellGridMin) + RasterizationFloat(cellGridSize) * RasterizationFloat(0.5);
                auto const cellCenterWorld =
                  RasterizationFloat(FloatGA::GetBoxMinC(m_boxSpace, dimensionID)) + cellGridCenter * derasterizerFactors[dimensionID];
                auto const halfLooseCellSizeWorld =
                  RasterizationFloat(cellGridSize) * RasterizationFloat(LOOSE_FACTOR * 0.5) * derasterizerFactors[dimensionID];

                auto const looseMin = FloatScalar(cellCenterWorld - halfLooseCellSizeWorld);
                auto const looseMax = FloatScalar(cellCenterWorld + halfLooseCellSizeWorld);
                if (!FloatGA::DoesBoxContainBox(
                      looseMin,
                      looseMax,
                      static_cast<FloatScalar>(FloatGA::GetBoxMinC(boxF, dimensionID)),
                      static_cast<FloatScalar>(FloatGA::GetBoxMaxC(boxF, dimensionID)),
                      GA::BASE_TOLERANCE))
                {
                  isContained = false;
                }
              });

              if (isContained)
                break;

              ++levelID;
            }
          }

          return { boxCenterGrid, levelID };
        },
        m_rasterization);
    }

  private:
    struct NativeRasterizationFactors
    {
      using Float = FloatScalar;

      std::array<FloatScalar, GA::DIMENSION_NO> sizeInDimensions = {};
      std::array<FloatScalar, GA::DIMENSION_NO> rasterizerFactors = {};
      std::array<FloatScalar, GA::DIMENSION_NO> derasterizerFactors = {};

      template<typename TArchive>
      void serialize(TArchive& ar)
      {
        ar& ORTHOTREE_NVP_INT(sizeInDimensions);
        ar& ORTHOTREE_NVP_INT(rasterizerFactors);
        ar& ORTHOTREE_NVP_INT(derasterizerFactors);
      }
    };

    // float32_t with large maxDepthID would lead to precision issues, increase double precision is required.
    struct ForcedDoubleRasterizationFactors
    {
      using Float = double;

      std::array<double, GA::DIMENSION_NO> sizeInDimensions = {};
      std::array<double, GA::DIMENSION_NO> rasterizerFactors = {};
      std::array<double, GA::DIMENSION_NO> derasterizerFactors = {};

      template<typename TArchive>
      void serialize(TArchive& ar)
      {
        ar& ORTHOTREE_NVP_INT(sizeInDimensions);
        ar& ORTHOTREE_NVP_INT(rasterizerFactors);
        ar& ORTHOTREE_NVP_INT(derasterizerFactors);
      }
    };

  private:
    GridID m_maxRasterResolution = {};
    GridID m_maxRasterID = {};

    FloatScalar m_volumeOfOverallSpace = {};
    FloatBox m_boxSpace = FloatGA::MakeBox();
    FloatVector m_sizeInDimensions = FloatGA::MakePoint();

    std::variant<NativeRasterizationFactors, ForcedDoubleRasterizationFactors> m_rasterization = {};
  };
} // namespace OrthoTree::detail


namespace OrthoTree::detail
{

  template<dim_t DIMENSION_NO, depth_t MAX_ALLOWED_DEPTH_ID>
  struct MortonSpaceIndexing
  {
#ifdef ORTHOTREE__LOCATIONCODE_32
    static auto constexpr IS_32BIT_LOCATION = DIMENSION_NO <= 3;
#else
    static auto constexpr IS_32BIT_LOCATION = DIMENSION_NO <= 2;
#endif
    static auto constexpr IS_64BIT_LOCATION = !IS_32BIT_LOCATION && DIMENSION_NO < 15;

    // Indexing can be solved with integral types (above this, internal container will be changed to std::map)
    static auto constexpr IS_LINEAR_TREE = IS_32BIT_LOCATION || IS_64BIT_LOCATION;

    static auto constexpr MAX_NONLINEAR_DEPTH_ID = depth_t{ 4 };

    using UnderlyingInt = std::conditional_t<IS_32BIT_LOCATION, uint32_t, uint64_t>;
    using ChildID = UnderlyingInt;

    // Max number of children
    static auto constexpr CHILD_NO = detail::pow2_ce<DIMENSION_NO, ChildID>();

    // Mask for child bit part
    static auto constexpr CHILD_MASK = detail::pow2_ce<DIMENSION_NO, ChildID>() - 1;

    // Max value: 2 ^ nDepth ^ DIMENSION_NO * 2 (signal bit)
    using LinearLocationID = UnderlyingInt;
    using NonLinearLocationID = bitset_arithmetic<DIMENSION_NO * MAX_NONLINEAR_DEPTH_ID + 1>;
    using LocationID = typename std::conditional_t<IS_LINEAR_TREE, LinearLocationID, NonLinearLocationID>;
    using NodeID = LocationID; // same as the LocationID, but depth is signed by a sentinel bit.
    using LocationIDCR = typename std::conditional_t<IS_LINEAR_TREE, LocationID const, LocationID const&>;
    using NodeIDCR = LocationIDCR;
    template<typename T>
    using DimArray = std::array<T, DIMENSION_NO>;

    // Type system determined maximal depth id due to the resolution.
    static auto constexpr MAX_THEORETICAL_DEPTH_ID =
      IS_LINEAR_TREE ? static_cast<depth_t>((CHAR_BIT * sizeof(NodeID) - 1 /*sentinel bit*/)) / DIMENSION_NO : MAX_NONLINEAR_DEPTH_ID;

  private:
    struct GeneralLocationData
    {
      LocationID locationID;
      depth_t depthID;

      constexpr GeneralLocationData() noexcept = default;
      constexpr GeneralLocationData(LocationID locationID, depth_t depthID) noexcept
      : locationID(locationID)
      , depthID(depthID)
      {}

      constexpr depth_t GetDepthID() const noexcept { return depthID; }
      constexpr LocationID GetLocationID() const noexcept { return locationID; }

      template<bool IS_ELEMENT_DEPTH_SPECIFIC = true>
      static constexpr bool IsLess(GeneralLocationData const& leftLocation, GeneralLocationData const& rightLocation) noexcept
      {
        if constexpr (IS_ELEMENT_DEPTH_SPECIFIC)
        {
          auto const leftLocationID = leftLocation.locationID;
          auto const rightLocationID = rightLocation.locationID;
          return (leftLocationID < rightLocationID) || ((leftLocationID == rightLocationID) && (leftLocation.depthID < rightLocation.depthID));
        }
        else
        {
          return leftLocation.locationID < rightLocation.locationID;
        }
      }

      constexpr bool operator==(GeneralLocationData rhs) const noexcept { return locationID == rhs.locationID && depthID == rhs.depthID; }
    };

    struct CompactLocationData
    {
    private:
      static constexpr std::size_t DEPTH_ID_BIT_COUNT = 5;
      static constexpr uint64_t DEPTH_ID_MASK = ((1ULL << DEPTH_ID_BIT_COUNT) - 1);

      // upper 59 bits are reserved for location id -> 19 levels for 3D
      // lower 5 bits are reserved for depth id
      uint64_t locationAndDepthID;

    public:
      constexpr CompactLocationData() noexcept = default;
      constexpr CompactLocationData(LocationID locationID, uint64_t depthID) noexcept
      : locationAndDepthID((static_cast<uint64_t>(locationID) << DEPTH_ID_BIT_COUNT) | depthID)
      {}

      constexpr depth_t GetDepthID() const noexcept { return static_cast<depth_t>(locationAndDepthID & DEPTH_ID_MASK); }
      constexpr LocationID GetLocationID() const noexcept { return static_cast<LocationID>(locationAndDepthID >> DEPTH_ID_BIT_COUNT); }

      template<bool IS_ELEMENT_DEPTH_SPECIFIC = true>
      static constexpr bool IsLess(CompactLocationData const& leftLocation, CompactLocationData const& rightLocation) noexcept
      {
        if constexpr (IS_ELEMENT_DEPTH_SPECIFIC)
          return leftLocation.locationAndDepthID < rightLocation.locationAndDepthID;
        else
          return (leftLocation.locationAndDepthID & ~DEPTH_ID_MASK) < (rightLocation.locationAndDepthID & ~DEPTH_ID_MASK);
      }

      constexpr bool operator==(CompactLocationData rhs) const noexcept { return locationAndDepthID == rhs.locationAndDepthID; }
    };

  public:
    struct Location
    {
    private:
      static constexpr bool IS_COMPACT_STORAGE = MAX_ALLOWED_DEPTH_ID <= 19 && DIMENSION_NO == 3;
      using LocationData = std::conditional_t<IS_COMPACT_STORAGE, CompactLocationData, GeneralLocationData>;

      LocationData locationData;

    public:
      constexpr Location() noexcept = default;
      constexpr Location(LocationID locationID, depth_t depthID) noexcept
      : locationData(locationID, depthID)
      {}

      constexpr depth_t GetDepthID() const noexcept { return locationData.GetDepthID(); }
      constexpr LocationID GetLocationID() const noexcept { return locationData.GetLocationID(); }

      constexpr bool operator<(Location const& rightLocation) const noexcept { return IsLess<true>(*this, rightLocation); }

      constexpr bool operator==(Location const& rightLocation) const noexcept { return locationData == rightLocation.locationData; }

      template<bool IS_ELEMENT_DEPTH_SPECIFIC = true>
      static constexpr bool IsLess(Location const& leftLocation, Location const& rightLocation) noexcept
      {
        return LocationData::template IsLess<IS_ELEMENT_DEPTH_SPECIFIC>(leftLocation.locationData, rightLocation.locationData);
      }
    };

    static constexpr Location GetRootLocation() noexcept { return Location(LocationID{}, 0); }

    class ChildCheckerFixedDepth
    {
    public:
      constexpr ChildCheckerFixedDepth(depth_t examinedLevel, LocationIDCR locationID) noexcept
      : m_mask((LocationID(CHILD_MASK)) << (examinedLevel * DIMENSION_NO))
      , m_childFlag(locationID & m_mask)
      {}

      ChildID GetChildID(depth_t examinedLevel) const noexcept { return CastMortonIDToChildID(m_childFlag >> (examinedLevel * DIMENSION_NO)); }

      constexpr bool Test(LocationIDCR locationID) const noexcept { return (locationID & m_mask) == m_childFlag; }

    private:
      LocationID m_mask;
      LocationID m_childFlag;
    };

    class ChildKeyGenerator
    {
    public:
      constexpr ChildKeyGenerator() noexcept = default;
      explicit constexpr ChildKeyGenerator(NodeIDCR parentNodeKey) noexcept
      : m_parentFlag(parentNodeKey << DIMENSION_NO)
      {}

      constexpr ChildKeyGenerator(ChildKeyGenerator const&) noexcept = default;
      constexpr ChildKeyGenerator(ChildKeyGenerator&&) noexcept = default;

      constexpr NodeID GetChildNodeKey(ChildID childID) const noexcept { return m_parentFlag | NodeID(childID); }

    private:
      NodeID m_parentFlag = {};
    };

    static constexpr NodeID GetNodeID(LocationIDCR locationIDOnDepth, depth_t depthID) noexcept
    {
      assert(locationIDOnDepth < (NodeID(1) << (depthID * DIMENSION_NO)));
      return (NodeID{ 1 } << (depthID * DIMENSION_NO)) | locationIDOnDepth;
    }

    template<typename T>
    static constexpr NodeID GetNodeID(T&& location, depth_t maxDepthID) noexcept
      requires requires(T t) {
        t.GetDepthID();
        t.GetLocationID();
      }
    {
      auto depthID = location.GetDepthID();
      auto locationID = location.GetLocationID();
      return (NodeID{ 1 } << (depthID * DIMENSION_NO)) | (locationID >> ((maxDepthID - depthID) * DIMENSION_NO));
    }


    static constexpr NodeID GetNodeID(LocationIDCR locationID, depth_t depthID, depth_t maxDepthID) noexcept
    {
      assert((locationID >> (maxDepthID * DIMENSION_NO)) == 0);
      return (NodeID{ 1 } << (depthID * DIMENSION_NO)) | (locationID >> ((maxDepthID - depthID) * DIMENSION_NO));
    }

    static constexpr NodeID GetRootKey() noexcept { return NodeID{ 1 }; }

    static constexpr NodeID GetNoneKey() noexcept { return NodeID{ 0 }; }

    static constexpr bool IsValidKey(LinearLocationID key) noexcept { return key > 0; }

    static bool IsValidKey(NonLinearLocationID const& key) noexcept { return key.any(); }

    static constexpr NodeID GetParentKey(NodeIDCR key) noexcept { return key >> DIMENSION_NO; }
    static constexpr bool IsParentKey(NodeIDCR childKey, NodeIDCR possibleAncestorKey) noexcept
    {
      auto const childDepth = GetDepthID(childKey);
      auto const ancestorDepth = GetDepthID(possibleAncestorKey);

      if (ancestorDepth >= childDepth)
        return false;

      const auto shift = (childDepth - ancestorDepth) * DIMENSION_NO;

      return (childKey >> shift) == possibleAncestorKey;
    }

    static constexpr depth_t GetDepthID(NodeID key) noexcept
    {
      assert(IsValidKey(key));
      if constexpr (IS_LINEAR_TREE)
      {
        depth_t const usedBitNo = std::bit_width(key) - 1;
        return usedBitNo / DIMENSION_NO;
      }
      else
      {
        for (depth_t d = 0; IsValidKey(key); ++d, key = GetParentKey(key))
          if (key == 1) // If only sentinel bit remains, exit with node depth
            return d;

        ORTHOTREE_CRASH("Bad key! Internal error!"); // Bad key
      }
    }

    static constexpr NodeID RemoveSentinelBit(NodeIDCR key, std::optional<depth_t> depthIDOptional = std::nullopt) noexcept
    {
      assert(IsValidKey(key));
      if constexpr (IS_LINEAR_TREE)
      {
        auto const sentinelBitPosition = std::bit_width(key) - 1;
        return key - (NodeID{ 1 } << sentinelBitPosition);
      }
      else
      {
        auto const depthID = depthIDOptional.has_value() ? depthIDOptional.value() : GetDepthID(key);
        auto const sentinelBitPosition = depthID * DIMENSION_NO;
        return key - (NodeID{ 1 } << sentinelBitPosition);
      }
    }

    static constexpr LocationID GetLocationIDOnExaminedLevel(LocationIDCR locationID, depth_t examinationLevel) noexcept
    {
      return locationID >> (examinationLevel * DIMENSION_NO);
    }

    static constexpr bool IsAllChildTouched(std::array<LocationID, 2> const& locationIDRange, depth_t examinationLevel) noexcept
    {
      assert(examinationLevel > 0);
      return IsValidKey((locationIDRange[1] - locationIDRange[0]) >> (examinationLevel * DIMENSION_NO - 1));
    }


    static constexpr bool IsAllChildTouched(LocationIDCR locationDifference, depth_t examinationLevel) noexcept
    {
      assert(examinationLevel > 0);
      return (CastMortonIDToChildID(locationDifference >> ((examinationLevel - 1) * DIMENSION_NO)) ^ CHILD_MASK) == 0;
    }

    static constexpr bool IsAllChildTouched(ChildID touchedDimensionsFlag) noexcept { return touchedDimensionsFlag == CHILD_MASK; }

    static constexpr NodeID GetLowestCommonAncestor(NodeID nodeID1, NodeID nodeID2) noexcept
    {
      if (nodeID1 == nodeID2)
        return nodeID1;

      auto const depthID1 = GetDepthID(nodeID1);
      auto const depthID2 = GetDepthID(nodeID2);
      if (depthID1 > depthID2)
        nodeID1 >>= (depthID1 - depthID2) * DIMENSION_NO;
      else if (depthID2 > depthID1)
        nodeID2 >>= (depthID2 - depthID1) * DIMENSION_NO;

      NodeID const differentNodeBits = nodeID1 ^ nodeID2;
      auto const differentBitWidth = detail::bit_width(differentNodeBits);

      // ceil
      auto const differentLevelNum = (differentBitWidth + DIMENSION_NO - 1) / DIMENSION_NO;
      return nodeID1 >> (differentLevelNum * DIMENSION_NO);
    }

    static constexpr NodeID GetLowestCommonAncestor(Location location1, Location location2, depth_t maxDepthID) noexcept
    {
      if (location1 == location2)
        return GetNodeID(location1, maxDepthID);

      auto const depthID1 = location1.GetDepthID();
      auto const depthID2 = location2.GetDepthID();

      auto locationID = location1.GetLocationID();
      LocationID const differentNodeBits = locationID ^ location2.GetLocationID();
      auto const differentBitWidth = detail::bit_width(differentNodeBits);

      // ceil
      auto const differentLevelNum = depth_t((differentBitWidth + DIMENSION_NO - 1) / DIMENSION_NO);
      auto depthID = std::min(std::min(depthID1, depthID2), maxDepthID - differentLevelNum);
      auto levelID = maxDepthID - depthID;
      return GetNodeID(locationID >> (levelID * DIMENSION_NO), depthID);
    }

    template<bool IS_ELEMENT_DEPTH_SPECIFIC = true>
    class LowestCommonAncestorCalculator
    {
    public:
      constexpr LowestCommonAncestorCalculator() noexcept = default;

      constexpr explicit LowestCommonAncestorCalculator(Location location) noexcept
      : m_minDepthID(location.GetDepthID())
      , m_base(location.GetLocationID())
      {}

      constexpr void Add(Location location) noexcept
      {
        if constexpr (IS_ELEMENT_DEPTH_SPECIFIC)
          m_minDepthID = std::min(m_minDepthID, location.GetDepthID());

        m_diff |= (m_base ^ location.GetLocationID());
      }

      constexpr Location GetLocation(depth_t maxDepthID) const noexcept
      {
        auto const levelIDDiff = (detail::bit_width(m_diff) + DIMENSION_NO - 1) / DIMENSION_NO;
        auto const depthID = std::min(m_minDepthID, maxDepthID - levelIDDiff);

        return Location(m_base, depthID);
      }

      constexpr NodeID GetNodeID(depth_t maxDepthID) const noexcept
      {
        auto const levelIDDiff = (detail::bit_width(m_diff) + DIMENSION_NO - 1) / DIMENSION_NO;
        auto const depthID = std::min(m_minDepthID, maxDepthID - levelIDDiff);
        assert(levelIDDiff <= maxDepthID);
        assert(depthID <= m_minDepthID);

        return (NodeID{ 1 } << (depthID * DIMENSION_NO)) | (m_base >> ((maxDepthID - depthID) * DIMENSION_NO));
      }

    private:
      depth_t m_minDepthID = std::numeric_limits<depth_t>::max();
      LocationID m_base = {};
      LocationID m_diff = {};
    };

  private: // Morton aid functions
    static consteval LocationID GetSwarMask(std::size_t runWidth) noexcept
    {
      constexpr std::size_t maxBits = MAX_THEORETICAL_DEPTH_ID;
      auto mask = LocationID{ 0 };
      for (std::size_t i = 0; i < maxBits; ++i)
      {
        auto const bitPos = (i / runWidth) * (runWidth * DIMENSION_NO) + (i % runWidth);
        mask |= LocationID{ 1 } << bitPos;
      }
      return mask;
    }

    // Spreads low MAX_THEORETICAL_DEPTH_ID bits of input so bit i moves to i * DIMENSION_NO
    static constexpr LocationID SpreadBits(GridID gridID) noexcept
    {
      static_assert(IS_LINEAR_TREE && DIMENSION_NO >= 2);
      static_assert(sizeof(GridID) == 4);
      static_assert(sizeof(LocationID) == 4 || sizeof(LocationID) == 8, "Unsupported LocationID size");

      constexpr std::size_t maxBits = MAX_THEORETICAL_DEPTH_ID;
      constexpr std::size_t stageCount = static_cast<std::size_t>(std::bit_width(maxBits - 1));

      auto locationID = LocationID{ gridID } & GetSwarMask(std::size_t{ 1 } << stageCount);
      [&]<std::size_t... Stages>(std::index_sequence<Stages...>) noexcept {
        (
          [&](auto stage) noexcept {
            constexpr std::size_t s = stageCount - 1 - decltype(stage)::value;
            constexpr std::size_t w = std::size_t{ 1 } << s;
            constexpr std::size_t shift = w * (DIMENSION_NO - 1);
            constexpr LocationID mask = GetSwarMask(w);
            locationID = (locationID ^ (locationID << shift)) & mask;
          }(std::integral_constant<std::size_t, Stages>{}),
          ...);
      }(std::make_index_sequence<stageCount>{});

      return locationID;
    }

    // Compacts every DIMENSION_NO-th bit into low MAX_THEORETICAL_DEPTH_ID bits (inverse of SpreadBits)
    static constexpr GridID CompactBits(LocationID locationID) noexcept
    {
      static_assert(IS_LINEAR_TREE && DIMENSION_NO >= 2);
      static_assert(sizeof(GridID) == 4);
      static_assert(sizeof(LocationID) == 4 || sizeof(LocationID) == 8, "Unsupported LocationID size");

      constexpr std::size_t maxBits = MAX_THEORETICAL_DEPTH_ID;
      constexpr std::size_t stageCount = static_cast<std::size_t>(std::bit_width(maxBits - 1));

      locationID &= GetSwarMask(1);
      [&]<std::size_t... Stages>(std::index_sequence<Stages...>) noexcept {
        (
          [&](auto stage) noexcept {
            constexpr std::size_t s = decltype(stage)::value;
            constexpr std::size_t w = std::size_t{ 1 } << s;
            constexpr std::size_t shift = w * (DIMENSION_NO - 1);
            constexpr LocationID mask = GetSwarMask(w * 2);
            locationID = (locationID ^ (locationID >> shift)) & mask;
          }(std::integral_constant<std::size_t, Stages>{}),
          ...);
      }(std::make_index_sequence<stageCount>{});

      return static_cast<GridID>(locationID);
    }

    static consteval LocationID GetBitPattern()
    {
      constexpr auto size = sizeof(LocationID) * CHAR_BIT;
      constexpr auto maxDepth = (size - 1) / DIMENSION_NO;

      auto bitPattern = LocationID{ 0 };
      auto shift = LocationID{ 0 };
      for (dim_t depthID = 0; depthID < maxDepth; ++depthID, shift += DIMENSION_NO)
        bitPattern |= LocationID{ 1 } << shift;

      return bitPattern;
    }

    static consteval std::array<LocationID, DIMENSION_NO> GetBitPatterns()
    {
      constexpr auto bitPattern = GetBitPattern();

      std::array<LocationID, DIMENSION_NO> bitPatterns;
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        bitPatterns[dimensionID] = bitPattern << dimensionID;

      return bitPatterns;
    }

  public:
    static LocationID Encode(DimArray<GridID> const& gridID) noexcept
    {
      if constexpr (DIMENSION_NO == 1)
      {
        return LocationID(gridID[0]);
      }
#ifdef ORTHOTREE_BMI2_PDEP_AVAILABLE
      else if constexpr (DIMENSION_NO == 2)
      {
        if constexpr (IS_32BIT_LOCATION)
        {
          return _pdep_u32(gridID[1], 0b10101010'10101010'10101010'10101010) | _pdep_u32(gridID[0], 0b01010101'01010101'01010101'01010101);
        }
        else
        {
          static constexpr auto bitPatterns = GetBitPatterns();
          return _pdep_u64(gridID[1], bitPatterns[1]) | _pdep_u64(gridID[0], bitPatterns[0]);
        }
      }
      else if constexpr (DIMENSION_NO == 3)
      {
        if constexpr (IS_32BIT_LOCATION)
        {
          return _pdep_u32(gridID[2], 0b00100100'10010010'01001001'00100100) | _pdep_u32(gridID[1], 0b10010010'01001001'00100100'10010010) |
                 _pdep_u32(gridID[0], 0b01001001'00100100'10010010'01001001);
        }
        else
        {
          static constexpr auto bitPatterns = GetBitPatterns();
          return _pdep_u64(gridID[2], bitPatterns[2]) | _pdep_u64(gridID[1], bitPatterns[1]) | _pdep_u64(gridID[0], bitPatterns[0]);
        }
      }
      else if constexpr (IS_64BIT_LOCATION)
      {
        static constexpr auto bitPatterns = GetBitPatterns();

        auto locationID = LocationID{};
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          locationID |= _pdep_u64(gridID[dimensionID], bitPatterns[dimensionID]);

        return locationID;
      }
#else
      else if constexpr (IS_LINEAR_TREE)
      {
        return [&]<std::size_t... Is>(std::index_sequence<Is...>) noexcept {
          return ((SpreadBits(gridID[Is]) << Is) | ...);
        }(std::make_index_sequence<DIMENSION_NO>{});
      }
#endif
      else
      {
        auto msb = gridID[0];
        for (dim_t dimensionID = 1; dimensionID < DIMENSION_NO; ++dimensionID)
          msb |= gridID[dimensionID];

        LocationID locationID = 0;
        GridID mask = 1;
        for (dim_t i = 0; msb; mask <<= 1, msb >>= 1, ++i)
        {
          ORTHOTREE_LOOPIVDEP
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            auto const shift = dimensionID + i * DIMENSION_NO;
            if constexpr (IS_LINEAR_TREE)
            {
              locationID |= static_cast<LocationID>(gridID[dimensionID] & mask) << (shift - i);
            }
            else
            {
              locationID.set(shift, gridID[dimensionID] & mask);
            }
          }
        }
        return locationID;
      }
    }

    static DimArray<GridID> Decode(NodeIDCR nodeKey, depth_t maxDepthID) noexcept
    {
      auto const depthID = GetDepthID(nodeKey);
      auto gridID = DimArray<GridID>{};
      if constexpr (DIMENSION_NO == 1)
      {
        auto const examinationLevelID = maxDepthID - depthID;
        gridID[0] = GridID(RemoveSentinelBit(nodeKey) << examinationLevelID);
      }
#ifdef ORTHOTREE_BMI2_PDEP_AVAILABLE
      else if constexpr (IS_LINEAR_TREE)
      {
        static constexpr auto bitPatterns = GetBitPatterns();

        auto const examinationLevelID = maxDepthID - depthID;
        const auto locationID = RemoveSentinelBit(nodeKey) << examinationLevelID * DIMENSION_NO;
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          if constexpr (IS_32BIT_LOCATION)
          {
            gridID[dimensionID] = GridID(_pext_u32(locationID, bitPatterns[dimensionID]));
          }
          else
          {
            gridID[dimensionID] = GridID(_pext_u64(locationID, bitPatterns[dimensionID]));
          }
        }
      }
#else
      else if constexpr (IS_LINEAR_TREE)
      {
        auto const examinationLevelID = maxDepthID - depthID;
        auto const cleanKey = RemoveSentinelBit(nodeKey);
        [&]<std::size_t... Is>(std::index_sequence<Is...>) noexcept {
          ((gridID[Is] = CompactBits(cleanKey >> Is) << examinationLevelID), ...);
        }(std::make_index_sequence<DIMENSION_NO>{});
      }
#endif
      else
      {
        auto constexpr mask = LocationID{ 1 };
        for (depth_t examinationLevelID = maxDepthID - depthID, shift = 0; examinationLevelID < maxDepthID; ++examinationLevelID)
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID, ++shift)
          {
            if constexpr (IS_LINEAR_TREE)
            {
              gridID[dimensionID] |= ((nodeKey >> shift) & mask) << examinationLevelID;
            }
            else
            {
              gridID[dimensionID] |= GridID{ nodeKey[shift] } << examinationLevelID;
            }
          }
      }
      return gridID;
    }

    static ChildID CastMortonIDToChildID(NonLinearLocationID const& bs) noexcept
    {
      assert(bs <= NonLinearLocationID(std::numeric_limits<ChildID>::max()));
      return bs.to_ullong();
    }

    static constexpr ChildID CastMortonIDToChildID(LinearLocationID morton) noexcept { return morton; }

    static ChildID GetChildID(NodeIDCR key) noexcept
    {
      if constexpr (IS_LINEAR_TREE)
      {
        auto constexpr childMask = LocationID(CHILD_MASK);
        return CastMortonIDToChildID(key & childMask);
      }
      else
      {
        auto childID = NodeID{};
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          childID.set(dimensionID, key[dimensionID]);
        }

        return CastMortonIDToChildID(childID);
      }
    }

    static ChildID GetNonDirectChildID(NodeIDCR parentNodeID, NodeID childNodeID) noexcept
    {
      auto const parentDepthID = GetDepthID(parentNodeID);
      auto const childDepthID = GetDepthID(childNodeID);
      assert(childDepthID > parentDepthID);
      childNodeID >>= (childDepthID - parentDepthID - 1) * DIMENSION_NO;
      return GetChildID(childNodeID);
    }

    static constexpr ChildID GetChildID(LocationIDCR childNodeKey, depth_t examinationLevelID) noexcept
    {
      return GetChildID(childNodeKey >> (DIMENSION_NO * (examinationLevelID - 1)));
    }

    static constexpr NodeID GetDirectChildNodeID(NodeID parentNodeID, NodeID childNodeID) noexcept
    {
      auto const parentDepthID = GetDepthID(parentNodeID);
      auto const childDepthID = GetDepthID(childNodeID);
      assert(parentDepthID < childDepthID);
      auto const depthDiff = childDepthID - parentDepthID;
      if (depthDiff == 1)
        return childNodeID;
      else
        return childNodeID >> (DIMENSION_NO * (depthDiff - 1));
    }

    static constexpr ChildID GetChildIDByDepth(depth_t parentDepth, depth_t childDepth, LocationIDCR childNodeKey) noexcept
    {
      auto const depthDifference = childDepth - parentDepth;
      assert(depthDifference > 0);
      return GetChildID(childNodeKey, depthDifference);
    }

    static constexpr bool IsChildInGreaterSegment(ChildID childID, dim_t dimensionID) noexcept { return (ChildID{ 1 } << dimensionID) & childID; }

    static constexpr bool IsChildInGreaterSegment(NonLinearLocationID const& locationID, dim_t dimensionID) noexcept
    {
      return locationID[dimensionID];
    }

    static constexpr std::array<LocationID, 2> GetRangeLocationID(std::array<DimArray<GridID>, 2> const& gridIDRange) noexcept
    {
      return { Encode(gridIDRange[0]), Encode(gridIDRange[1]) };
    }

    static constexpr Location GetLocation(auto&& locationID, depth_t maxDepthID) noexcept { return Location(locationID, maxDepthID); }

    static constexpr Location GetRangeLocation(auto&& gridIDRange, depth_t maxDepthID) noexcept
    {
      if (gridIDRange[0] == gridIDRange[1])
        return Location(Encode(gridIDRange[0]), maxDepthID);

      auto locationIDRange = std::array<LocationID, 2>{ Encode(gridIDRange[0]), Encode(gridIDRange[1]) };
      auto const locationDifference = locationIDRange[0] ^ locationIDRange[1];

      depth_t levelID = 0;
      if constexpr (IS_LINEAR_TREE)
      {
        auto const differentBitNo = std::bit_width(locationDifference);
        levelID = (differentBitNo + DIMENSION_NO - 1) / DIMENSION_NO;
      }
      else
      {
        for (auto diffLocationFlag = locationDifference; diffLocationFlag != 0; diffLocationFlag >>= DIMENSION_NO)
          ++levelID;
      }

      assert(0 < levelID && levelID <= maxDepthID);

      auto const shift = levelID * DIMENSION_NO;
      return Location((locationIDRange[0] >> shift) << shift, maxDepthID - levelID);
    }
  };
} // namespace OrthoTree::detail

namespace OrthoTree::detail
{
  template<typename TGeometryAdapter, bool ALLOW_OUT_OF_SPACE_INSERTION, double LOOSE_FACTOR, depth_t MAX_ALLOWED_DEPTH_ID>
  class MortonGridSpaceIndexing : public MortonSpaceIndexing<TGeometryAdapter::DIMENSION_NO, MAX_ALLOWED_DEPTH_ID>
  {
    static constexpr dim_t DIMENSION_NO = TGeometryAdapter::DIMENSION_NO;
    using SI = MortonSpaceIndexing<DIMENSION_NO, MAX_ALLOWED_DEPTH_ID>;

  public:
    using TVector = typename TGeometryAdapter::Vector;
    using TBox = typename TGeometryAdapter::Box;
    using FloatGA = FloatGeometryAdapterOf<TGeometryAdapter>;
    using FloatVector = typename FloatGA::Vector;
    using FloatBox = typename FloatGA::Box;

  public:
    constexpr MortonGridSpaceIndexing() = default;

    template<typename TArchive, typename TGA, bool ALLOW_OUT_SPACE, double LOOSE, depth_t MAX_DP>
    friend void serialize(TArchive& ar, MortonGridSpaceIndexing<TGA, ALLOW_OUT_SPACE, LOOSE, MAX_DP>& si);

    constexpr MortonGridSpaceIndexing(depth_t maxDepthID, FloatBox const& boxSpace) noexcept
    : m_grid(GridSpaceIndexing<TGeometryAdapter>(maxDepthID, boxSpace))
    , m_maxDepthID(maxDepthID)
    {}

    constexpr MortonGridSpaceIndexing(depth_t maxDepthID, TBox const& boxSpace) noexcept
      requires(!std::is_same_v<FloatGA, TGeometryAdapter>)
    : m_grid(GridSpaceIndexing<TGeometryAdapter>(maxDepthID, boxSpace))
    , m_maxDepthID(maxDepthID)
    {}

  public:
    constexpr typename SI::Location GetInvalidLocation() const noexcept
    {
      if constexpr (ALLOW_OUT_OF_SPACE_INSERTION)
      {
        return typename SI::Location(typename SI::LocationID(), 0);
      }
      else
      {
        return typename SI::Location(typename SI::LocationID(), INVALID_DEPTH);
      }
    }

    constexpr typename SI::Location GetLocation(TVector const& point) const noexcept
    {
      auto gridID = m_grid.GetPointGridID(point);
      if (gridID[0] == INVALID_GRIDID) [[unlikely]]
        return GetInvalidLocation();

      return typename SI::Location(SI::Encode(gridID), m_maxDepthID);
    }

    constexpr typename SI::Location GetLocation(TBox const& box) const noexcept
    {
      if constexpr (LOOSE_FACTOR > 1.0)
      {
        auto [centerGridID, levelID] = m_grid.template GetLooseBoxGridData<LOOSE_FACTOR>(box);
        if (centerGridID[0] == INVALID_GRIDID) [[unlikely]]
          return GetInvalidLocation();

        auto const shift = levelID * DIMENSION_NO;
        return typename SI::Location(SI::Encode(centerGridID) >> shift << shift, m_maxDepthID - levelID);
      }
      else
      {
        auto boxGrid = m_grid.GetBoxGridID(box);
        if (boxGrid[0][0] == INVALID_GRIDID) [[unlikely]]
          return GetInvalidLocation();

        return SI::GetRangeLocation(boxGrid, m_maxDepthID);
      }
    }

    constexpr typename SI::NodeID GetNodeID(TVector const& point) const noexcept
    {
      auto gridID = m_grid.GetPointGridID(point);
      if (gridID[0] == INVALID_GRIDID) [[unlikely]]
      {
        if constexpr (ALLOW_OUT_OF_SPACE_INSERTION)
          return SI::GetRootKey();
        else
          return SI::GetNoneKey();
      }

      return SI::GetNodeID(SI::Encode(gridID), m_maxDepthID);
    }

    constexpr typename SI::NodeID GetNodeID(TBox const& box) const noexcept
    {
      auto location = GetLocation(box);
      if (location.GetDepthID() == INVALID_DEPTH) [[unlikely]]
        return {};

      return SI::GetNodeID(location, m_maxDepthID);
    }

    constexpr typename SI::NodeID GetNodeID(SI::Location const& location) const noexcept { return SI::GetNodeID(location, m_maxDepthID); }

    constexpr decltype(auto) GetMinPoint() const noexcept { return m_grid.GetMinPoint(); }

    constexpr decltype(auto) GetSize() const noexcept { return m_grid.GetSize(); }

    constexpr FloatVector CalculateNodeCenter(SI::NodeIDCR nodeID) const noexcept
    {
      return m_grid.CalculateGridCellCenter(SI::Decode(nodeID, m_maxDepthID), m_maxDepthID - SI::GetDepthID(nodeID));
    }

    constexpr void Move(TVector const& move) noexcept { m_grid.Move(move); }

  private:
    GridSpaceIndexing<TGeometryAdapter> m_grid;
    depth_t m_maxDepthID = INVALID_DEPTH;
  };

} // namespace OrthoTree::detail


/* Settings
* Use the following define-s before the header include

// PMR is used with MSVC only by default. To use PMR anyway
#define ORTHOTREE__USE_PMR

// To disable PMR on all platforms use:
#define ORTHOTREE__DISABLE_PMR

// If the depth is less than 10, 32bit location code is enough (otherwise 64bit will be used)
#define ORTHOTREE__LOCATIONCODE_32

// Contiguous container of geometry data does not have specified index type. Octree lib uses index_t for it, it can specified to int or std::size_t.
ORTHOTREE_INDEX_T__INT / ORTHOTREE_INDEX_T__SIZE_T / ORTHOTREE_INDEX_T__UINT_FAST32_T

// By default, the node interface is not available. Use this macro to make node-related functions public.
#define ORTHOTREE__PUBLIC_NODE_INTERFACE

// By default, the linear data interface is not available. Use this macro to make linear data-related functions public on Static Orthotrees.
#define ORTHOTREE__PUBLIC_LINEARDATA_INTERFACE

// Over 4 billion elements in the tree use 64bit index type for memory resource
#define ORTHOTREE__LARGE_DATASET

// Enable debug checks
#define ORTHOTREE__DEBUG_CHECKS
*/


#if (defined(ORTHOTREE__USE_PMR) || defined(_MSC_VER)) && !defined(ORTHOTREE__DISABLE_PMR)
#ifndef ORTHOTREE_IS_PMR_USED
#define ORTHOTREE_IS_PMR_USED
#endif // !ORTHOTREE_IS_PMR_USED
#endif

#if defined(ORTHOTREE_IS_PMR_USED) || (!defined(ORTHOTREE__DISABLE_PMR) && __has_include(<memory_resource>))
#define ORTHOTREE__HAS_PMR_HEADER 1


#include <memory_resource>


namespace OrthoTree::detail
{
  template<typename PmrMap>
  class EmbeddedResourcePmrMap
  {
  public:
    using MapType = PmrMap;
    using key_type = typename MapType::key_type;
    using mapped_type = typename MapType::mapped_type;
    using value_type = typename MapType::value_type;
    using size_type = typename MapType::size_type;
    using iterator = typename MapType::iterator;
    using const_iterator = typename MapType::const_iterator;
    using node_type = typename MapType::node_type;

    EmbeddedResourcePmrMap()
    : m_data(&m_resource)
    {}

    // Copy ctor: new resource, copy elements into it
    EmbeddedResourcePmrMap(const EmbeddedResourcePmrMap& other)
    : m_data(other.m_data, &m_resource)
    {}

    // Copy assignment: keep own resource, copy elements
    EmbeddedResourcePmrMap& operator=(const EmbeddedResourcePmrMap& other)
    {
      if (this == &other)
        return *this;

      m_data = other.m_data;
      return *this;
    }

    // Move ctor: keep own resource, move elements into it
    EmbeddedResourcePmrMap(EmbeddedResourcePmrMap&& other)
    : m_data(&m_resource)
    {
      m_data.insert(std::make_move_iterator(other.m_data.begin()), std::make_move_iterator(other.m_data.end()));
      other.m_data.clear();
    }

    // Move assignment
    EmbeddedResourcePmrMap& operator=(EmbeddedResourcePmrMap&& other)
    {
      if (this == &other)
        return *this;

      m_data.clear();
      m_data.insert(std::make_move_iterator(other.m_data.begin()), std::make_move_iterator(other.m_data.end()));
      other.m_data.clear();
      return *this;
    }

    // Iterators
    iterator begin() noexcept { return m_data.begin(); }
    const_iterator begin() const noexcept { return m_data.begin(); }
    const_iterator cbegin() const noexcept { return m_data.cbegin(); }

    iterator end() noexcept { return m_data.end(); }
    const_iterator end() const noexcept { return m_data.end(); }
    const_iterator cend() const noexcept { return m_data.cend(); }

    // Capacity
    bool empty() const noexcept { return m_data.empty(); }
    size_type size() const noexcept { return m_data.size(); }
    void reserve(size_type count)
      requires requires(MapType& m, size_type n) { m.reserve(n); }
    {
      m_data.reserve(count);
    }

    // Lookup
    iterator find(const key_type& key) { return m_data.find(key); }
    const_iterator find(const key_type& key) const { return m_data.find(key); }

    mapped_type& at(const key_type& key) { return m_data.at(key); }
    const mapped_type& at(const key_type& key) const { return m_data.at(key); }

#if (defined(_MSC_VER) && _MSVC_LANG >= 202002L) || (__cplusplus >= 202002L)
    bool contains(const key_type& key) const { return m_data.contains(key); }
#endif

    // Element access
    mapped_type& operator[](const key_type& key) { return m_data[key]; }

    mapped_type& operator[](key_type&& key) { return m_data[std::move(key)]; }

    // Modifiers
    template<typename... Args>
    std::pair<iterator, bool> emplace(Args&&... args)
    {
      return m_data.emplace(std::forward<Args>(args)...);
    }

    template<typename... Args>
    std::pair<iterator, bool> try_emplace(const key_type& key, Args&&... args)
    {
      return m_data.try_emplace(key, std::forward<Args>(args)...);
    }

    template<typename... Args>
    std::pair<iterator, bool> try_emplace(key_type&& key, Args&&... args)
    {
      return m_data.try_emplace(std::move(key), std::forward<Args>(args)...);
    }

    template<typename... Args>
    iterator emplace_hint(const_iterator hint, Args&&... args)
    {
      return m_data.emplace_hint(hint, std::forward<Args>(args)...);
    }

    template<typename... Args>
    iterator try_emplace(const_iterator hint, const key_type& key, Args&&... args)
    {
      return m_data.try_emplace(hint, key, std::forward<Args>(args)...);
    }

    template<typename... Args>
    iterator try_emplace(const_iterator hint, key_type&& key, Args&&... args)
    {
      return m_data.try_emplace(hint, std::move(key), std::forward<Args>(args)...);
    }

    void erase(iterator it) { m_data.erase(it); }
    size_type erase(const key_type& key) { return m_data.erase(key); }

    void clear() noexcept { m_data.clear(); }

    // Direct access if full map API needed
    MapType& Underlying() noexcept { return m_data; }
    const MapType& Underlying() const noexcept { return m_data; }

  private:
    // Each instance owns its allocator resource
    std::pmr::unsynchronized_pool_resource m_resource;

    // Container always bound to the local resource
    MapType m_data;
  };

  template<typename PmrMap>
  struct is_reference_stable<EmbeddedResourcePmrMap<PmrMap>> : is_reference_stable<PmrMap>
  {};

} // namespace OrthoTree::detail
#include <memory_resource>
#endif


namespace OrthoTree::detail
{
#ifdef ORTHOTREE_IS_PMR_USED
  constexpr bool USE_PMR = true;
#else
  constexpr bool USE_PMR = false;
#endif
} // namespace OrthoTree::detail


namespace OrthoTree
{
  enum class NodeGeometryStorage
  {
    None,     // Node does not contain geometry information, every geometry queries requires its calculation.
    MinPoint, // Node contains only the min-point. Node sizes are stored level-wise.
    MBR,      // Node contains the min-point and the size of the minimal bounding rectangle. It requires calculation on every insertion.
              //   Entity removal does not effect. Recommended for Loose trees, where the node overlapping would be large.
  };

  template<double IS_LOOSE_FACTOR_ = 1.0, NodeGeometryStorage NODE_GEOMETRY_STORAGE_ = NodeGeometryStorage::MinPoint, bool USE_REVERSE_MAPPING_ = false, bool USE_PMR = detail::USE_PMR>
  struct Configuration
  {
    // Geometry type cannot be mixed within the same octree.
    static constexpr bool IS_HOMOGENEOUS_GEOMETRY = true;

    // Loose tree's looseness factor. Recommended value for Box trees with ray-picking: 2.0
    static constexpr double LOOSE_FACTOR = IS_LOOSE_FACTOR_;

    // If true, out-of-handled space element will be stored in the root node. Otherwise, insertion will fail.
    static constexpr bool ALLOW_OUT_OF_SPACE_INSERTION = true;

    // If true, Reverse mapping (entityID -> nodeID) will be stored to speed up removal and update operations. Maintaining reverse mapping has significant overhead. (Dynamic datasets)
    static constexpr bool USE_REVERSE_MAPPING = USE_REVERSE_MAPPING_;

    // It determines the internal location data type sizes.
    // In 3D, 21: (maximum allowed depth for 3D), LocationID is an uint64_t, Location's size is over 64bit. Resolution: for 1km model-space is 0.5mm
    // In 3D, 19: Location's size is 57bit. Compact location storage is used for 3D. Resolution: for 1km model-space is 20mm
    // In 3D, 10: LocationID is an uint32_t, Location's size is over 32bit. Resolution: for 1km model-space is 1m
    // In 3D, 8: LocationID is an uint32_t, Location's size is 32bit. Resolution: for 1km model-space is 4m
    static constexpr depth_t MAX_ALLOWED_DEPTH_ID = depth_t{ 19 };

    static constexpr NodeGeometryStorage NODE_GEOMETRY_STORAGE = NODE_GEOMETRY_STORAGE_;

    // Target number of elements in nodes
    static constexpr std::size_t DEFAULT_TARGET_ELEMENT_NUM_IN_NODES = 16;

    // Associative container used for node storage (default: std::unordered_map)
    // Pointer-stability is checked via detail::is_reference_stable(), non-std containers are handled as non-pointer-stable.
#ifdef ORTHOTREE__HAS_PMR_HEADER
    template<typename TKey, typename TValue, typename THash>
    using UMapNodeContainer =
      std::conditional_t<USE_PMR, detail::EmbeddedResourcePmrMap<std::pmr::unordered_map<TKey, TValue, THash>>, std::unordered_map<TKey, TValue, THash>>;

    template<typename TKey, typename TValue, typename TComp>
    using MapNodeContainer =
      std::conditional_t<USE_PMR, detail::EmbeddedResourcePmrMap<std::pmr::map<TKey, TValue, TComp>>, std::map<TKey, TValue, TComp>>;
#else
    static_assert(!USE_PMR, "PMR requested, but <memory_resource> is not available or disabled.");

    template<typename TKey, typename TValue, typename THash>
    using UMapNodeContainer = std::unordered_map<TKey, TValue, THash>;

    template<typename TKey, typename TValue, typename TComp>
    using MapNodeContainer = std::map<TKey, TValue, TComp>;
#endif

    // Associative container used for reverse mapping storage (default: std::unordered_map) for keyed entities
    template<typename TKey, typename TValue, typename THash>
    using ReverseMapKeyed = std::unordered_map<TKey, TValue, THash>;

    // Associative container used for reverse mapping storage (default: std::vector) for indexed entities
    template<typename TValue>
    using ReverseMapIndexed = std::vector<TValue>;
  };

#ifdef ORTHOTREE__HAS_PMR_HEADER
#undef ORTHOTREE__HAS_PMR_HEADER
#endif

  template<NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MinPoint, bool USE_REVERSE_MAPPING = true>
  using PointConfiguration = Configuration<1.0, NODE_GEOMETRY_STORAGE, USE_REVERSE_MAPPING>;

  template<bool IS_LOOSE_TREE, NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MBR, bool USE_REVERSE_MAPPING = true>
  using BoxConfiguration = Configuration<IS_LOOSE_TREE ? 2.0 : 1.0, NODE_GEOMETRY_STORAGE, USE_REVERSE_MAPPING>;

} // namespace OrthoTree


namespace OrthoTree
{
  enum class EntityIdStrategy
  {
    ContiguousIndex, // Index-based ID, and the tree actively maintains the continuity of indexes (e.g. by swapping elements on removal, so indexes might change).
    StableIndex, // Index-based ID, contiguous upon creation, but removals may create "holes", keeping remaining indexes stable.
    EntityKeyed  // The entity itself contains the ID.
  };

  template<GeometryType GEOMETRY_TYPE_, typename TEntity, typename TEntityID, typename TEntityContainer, typename TEntityContainerView, typename TGeometry, typename TEntityIDHash = std::hash<TEntityID>>
  struct EntityAdapterDefault
  {
  public:
    // OctreeContainer requires the TEntityContainer to eliminate data conversion
    using EntityContainer = TEntityContainer;

    // Generally, EntityContainerView is used in the Core type
    using EntityContainerView = TEntityContainerView;

    // Underlying data, that could be anything
    using Entity = TEntity;

    // Trivially copyable type, that is stored in the nodes
    using EntityID = TEntityID;

    // Geometric representation of the Entity: Point/Box
    using Geometry = TGeometry;

    // Hash to store EntityID in hashmaps
    using Hash = TEntityIDHash;

    static constexpr GeometryType GEOMETRY_TYPE = GEOMETRY_TYPE_;

  private:
    using EntityContainerViewType = std::remove_cvref_t<EntityContainerView>;

    // Whether the Entity contains its ID or not. If IS_ENTITY_KEYED = false, integer-based EntityID-s is required, because continuous indexing should be maintained in the tree.
    static constexpr bool IS_ENTITY_KEYED =
      !(std::contiguous_iterator<typename EntityContainerViewType::iterator> && std::is_same_v<typename EntityContainerViewType::value_type, Geometry> &&
        std::is_integral_v<EntityID> && std::is_default_constructible_v<EntityID>);

  public:
    static constexpr EntityIdStrategy ENTITY_ID_STRATEGY = IS_ENTITY_KEYED ? EntityIdStrategy::EntityKeyed : EntityIdStrategy::ContiguousIndex;

  public: // General accessors
    static constexpr Entity GetEntity(EntityContainerView entities, EntityID const& entityID) noexcept { return detail::get(entities, entityID); }

    static constexpr EntityID GetEntityID(EntityContainerView entities, Entity const& entity) noexcept
    {
      return detail::getKeyPart(entities, entity);
    }

    static constexpr Geometry const& GetGeometry(EntityContainerView entities, EntityID const& entityID) noexcept
    {
      return detail::at(entities, entityID);
    }

    static constexpr Geometry const& GetGeometry(Entity const& entity) noexcept { return detail::getValuePart(entity); }

    static constexpr void SetGeometry(Entity& entity, Geometry const& geometry) noexcept { return detail::setValuePart(entity, geometry); }

    static constexpr std::size_t GetEntityCount(EntityContainerView entities) noexcept
    {
      if constexpr (std::ranges::sized_range<EntityContainerViewType>)
        return std::ranges::size(entities);
      else
        return std::distance(std::ranges::begin(entities), std::ranges::end(entities));
    }

  public: // ENTITY_ID_STRATEGY == EntityKeyed required overload
    static constexpr EntityID GetEntityID(Entity const& entity) noexcept { return detail::getKeyPart(entity); }

  public: // Container mutation
    // Insert entity into the container. Returns the EntityID of the newly inserted entity.
    static constexpr EntityID Insert(EntityContainer& entities, auto&& entity) noexcept
    {
      if constexpr (ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
      {
        auto const id = detail::getKeyPart(entities, entity);
        detail::emplace(entities, std::forward<decltype(entity)>(entity));
        return id;
      }
      else
      {
        auto const id = EntityID(entities.size());
        detail::emplace(entities, std::forward<decltype(entity)>(entity));
        return id;
      }
    }

    // Erase entity from the container by EntityID.
    static constexpr void Erase(EntityContainer& entities, EntityID entityID) noexcept
    {
      if constexpr (ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
        detail::erase(entities, entityID);
      else
      {
        if constexpr (std::is_signed_v<EntityID>)
        {
          if (entityID < 0)
            return;
        }
        if (static_cast<std::size_t>(entityID) >= entities.size())
          return;

        if constexpr (ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex)
          detail::erase(entities, std::next(entities.begin(), entityID));
      }
    }

    // Exchange (replace) the entity at the given EntityID with a new value. The EntityID does not change.
    static constexpr auto Exchange(EntityContainer& entities, EntityID entityID, auto&& entity) noexcept
    {
      if constexpr (ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
      {
        auto it = entities.find(entityID);
        assert(it != entities.end());
        using EntityRef = decltype(entity);
        if constexpr (std::is_lvalue_reference_v<EntityRef>)
          return Entity{ entityID, std::exchange(it->second, entity.second) };
        else
          return Entity{ entityID, std::exchange(it->second, std::move(entity.second)) };
      }
      else
      {
        return std::exchange(detail::at(entities, entityID), std::forward<decltype(entity)>(entity));
      }
    }

    // Clear all entities from the container.
    static constexpr void Clear(EntityContainer& entities) noexcept { detail::clear(entities); }

    // Check entity containment in the container
    static constexpr bool Contains(EntityContainer const& entities, EntityID entityID) noexcept
    {
      if constexpr (ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
        return detail::contains(entities, entityID);
      else
      {
        if constexpr (std::is_signed_v<EntityID>)
        {
          if (entityID < 0)
            return false;
        }
        return static_cast<std::size_t>(entityID) < entities.size();
      }
    }
  };

  template<typename TPoint>
  using PointEntitySpanAdapter = EntityAdapterDefault<GeometryType::Point, TPoint, index_t, std::vector<TPoint>, std::span<TPoint const>, TPoint>;

  template<typename TBox>
  using BoxEntitySpanAdapter = EntityAdapterDefault<GeometryType::Box, TBox, index_t, std::vector<TBox>, std::span<TBox const>, TBox>;

  template<
    typename TPoint,
    typename TEntityContainer = std::unordered_map<index_t, TPoint>,
    typename TEntityContainerView = TEntityContainer const&,
    typename THash = std::hash<typename TEntityContainer::key_type>>
  using PointEntityMapAdapter =
    EntityAdapterDefault<GeometryType::Point, typename TEntityContainer::value_type, typename TEntityContainer::key_type, TEntityContainer, TEntityContainerView, TPoint, THash>;

  template<
    typename TBox,
    typename TEntityContainer = std::unordered_map<index_t, TBox>,
    typename TEntityContainerView = TEntityContainer const&,
    typename THash = std::hash<typename TEntityContainer::key_type>>
  using BoxEntityMapAdapter =
    EntityAdapterDefault<GeometryType::Box, typename TEntityContainer::value_type, typename TEntityContainer::key_type, TEntityContainer, TEntityContainerView, TBox, THash>;
} // namespace OrthoTree


namespace OrthoTree
{

  template<typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  class OrthoTreeCoreBase
  {
  protected:
    using EA = TEntityAdapter;
    using GA = TGeometryAdapter;
    using CONFIG = TConfiguration;
    using FloatGA = FloatGeometryAdapterOf<GA>;
    using SI = detail::MortonSpaceIndexing<GA::DIMENSION_NO, CONFIG::MAX_ALLOWED_DEPTH_ID>;

    using TScalar = typename GA::Scalar;
    using TFloatScalar = typename GA::FloatScalar;
    using TVector = typename GA::Vector;
    using TBox = typename GA::Box;
    using TRay = typename GA::Ray;
    using TPlane = typename GA::Plane;

    using NodeVector = typename FloatGA::Vector;
    using NodeBox = typename FloatGA::Box;

    using TreeBox = detail::BoundingBoxMinPointAndSize<NodeVector>;
    using NodeMinPointAndSize = detail::BoundingBoxMinPointAndSize<NodeVector>;

    using NodeGeometry = std::conditional_t<
      CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint,
      NodeVector,
      std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR, NodeMinPointAndSize, std::monostate>>;

  private:
    static_assert(CONFIG::MAX_ALLOWED_DEPTH_ID <= MAX_DEPTH_ID, "MAX_ALLOWED_DEPTH_ID of Configuration is too large.");
    static_assert(CONFIG::LOOSE_FACTOR >= 1.0 && CONFIG::LOOSE_FACTOR <= 2.0, "Wrong loose factor for Loose trees.");

  private:
    std::size_t m_maxElementNum = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES;
    depth_t m_maxDepthID = INVALID_DEPTH;

  private: // Serialization
    static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

    template<typename TArchive, typename TEntityAdapter_, typename TGeometryAdapter_, typename TConfiguration_>
    friend void serialize(TArchive& ar, OrthoTreeCoreBase<TEntityAdapter_, TGeometryAdapter_, TConfiguration_>& core);

    std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR, TreeBox, std::monostate>
      m_nominalTreeBox;
    std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION, TreeBox, std::monostate> m_realTreeBox;
    std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint, std::vector<NodeVector>, std::monostate> m_nodeSize;

  public:
    using EntityContainerView = EA::EntityContainerView;
    using EntityID = EA::EntityID;
    using Entity = EA::Entity;
    using EntityGeometry = EA::Geometry;
    using ChildID = SI::ChildID;

  protected:
    constexpr OrthoTreeCoreBase() = default;

  protected:
    constexpr void InitBase(NodeVector const& treeMinPoint, NodeVector const& treeSize, depth_t maxDepthID, std::size_t maxElementNo) noexcept
    {
      ORTHOTREE_CRASH_IF(maxDepthID < 1, "maxDepthID must be larger than 0!");
      ORTHOTREE_CRASH_IF(
        maxDepthID > std::min(CONFIG::MAX_ALLOWED_DEPTH_ID, SI::MAX_THEORETICAL_DEPTH_ID),
        "maxDepthID is larger than the applicable with the current GA::DIMENSION_NO and Configuration::MAX_ALLOWED_DEPTH_ID!");
      ORTHOTREE_CRASH_IF(maxDepthID >= std::numeric_limits<uint8_t>::max(), "maxDepthID is too large.");
      ORTHOTREE_CRASH_IF(maxElementNo == 0, "maxElementNo must be larger than 0. It is allowed max entity number for one node.");
      ORTHOTREE_CRASH_IF(CHAR_BIT * sizeof(GridID) < maxDepthID, "GridID and maxDepthID are not compatible.");

      m_maxDepthID = maxDepthID;
      m_maxElementNum = maxElementNo;

      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        m_nominalTreeBox = TreeBox{ .minPoint = treeMinPoint, .size = treeSize };
        if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          m_realTreeBox = TreeBox{ .minPoint = treeMinPoint, .size = treeSize };
        }
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        // the 0-based depth size of the tree is m_maxDepthID+1, and a fictive childnode halfsize (+1) could be asked prematurely.
        depth_t constexpr additionalDepth = 2;
        auto const examinedDepthSize = m_maxDepthID + additionalDepth;

        auto constexpr multiplier = TFloatScalar(0.5);
        auto looseFactor = TFloatScalar(CONFIG::LOOSE_FACTOR);

        m_nodeSize.assign(examinedDepthSize, FloatGA::MakePoint());
        for (depth_t depthID = 0; depthID < examinedDepthSize; ++depthID, looseFactor *= multiplier)
          detail::static_for<GA::DIMENSION_NO>([&](auto dimensionID) noexcept {
            FloatGA::SetPointC(m_nodeSize[depthID], dimensionID, FloatGA::GetPointC(treeSize, dimensionID) * looseFactor);
          });
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        m_nominalTreeBox = TreeBox{ .minPoint = treeMinPoint, .size = treeSize };
      }
      else
      {
        static_assert(false);
      }
    }

    constexpr NodeBox GetNodeBox(depth_t depthID, auto const& nodeGeometry) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        return FloatGA::MakeBox(nodeGeometry.minPoint, FloatGA::Add(nodeGeometry.minPoint, nodeGeometry.size));
      }
      else
      {
        auto const& size = GetNodeSize(depthID);
        return FloatGA::MakeBox(nodeGeometry, FloatGA::Add(nodeGeometry, size));
      }
    }

    static constexpr NodeBox ComputeBoundingBox(EntityContainerView entities) noexcept
    {
      auto ext = FloatGA::MakeBoxInverted();
      for (auto const& entity : entities)
        detail::UniteInBox<FloatGA, GA>(ext, EA::GetGeometry(entity));
      return ext;
    }

  public:
    constexpr depth_t GetExaminationLevelID(depth_t depthID) const noexcept { return m_maxDepthID - depthID; }


    constexpr NodeVector CalculateNodeSize(depth_t depthID) const noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
    {
      return FloatGA::Multiply(m_nominalTreeBox.size, TFloatScalar(CONFIG::LOOSE_FACTOR) / static_cast<TFloatScalar>(detail::pow2(depthID)));
    }

  public:
    constexpr auto GetMaxDepthID() const noexcept { return m_maxDepthID; }
    constexpr auto GetMaxElementNum() const noexcept { return m_maxElementNum; }
    constexpr auto GetDepthNo() const noexcept { return m_maxDepthID + 1; }
    static constexpr bool AreChildNodesOverlapping() noexcept { return CONFIG::LOOSE_FACTOR > 1.0; }

  protected:
    constexpr decltype(auto) GetNodeSize(depth_t depthID) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (depthID == 0)
            return NodeVector(m_realTreeBox.size);
        }
        return CalculateNodeSize(depthID);
      }
      else
      {
        return m_nodeSize[depthID];
      }
    }

    constexpr NodeVector const& GetTreeBoxNominalMinPoint() const noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
    {
      return m_nominalTreeBox.minPoint;
    }

    constexpr NodeVector const& GetTreeBoxNominalSize() const noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
    {
      return m_nominalTreeBox.size;
    }

    constexpr NodeVector const& GetTreeBoxRealMinPoint() const noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
    {
      return m_realTreeBox.minPoint;
    }

    constexpr NodeVector const& GetTreeBoxRealSize() const noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
    {
      return m_realTreeBox.size;
    }

    constexpr void SetRealTreeMinPoint(NodeVector const& minPoint) noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
    {
      m_realTreeBox.minPoint = minPoint;
    }

    constexpr void SetRealTreeSize(NodeVector const& size) noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
    {
      m_realTreeBox.size = size;
    }

    constexpr void SetTreeSize(NodeVector const& treeSize) noexcept
      requires(CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        m_realTreeBox.size = treeSize;
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        m_nodeSize[0] = treeSize;
      }
    }

    constexpr void MoveTreeBox(NodeVector const& moveF) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        FloatGA::MovePoint(m_nominalTreeBox.minPoint, moveF);
      }
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        FloatGA::MovePoint(m_realTreeBox.minPoint, moveF);
      }
    }
  };

#define ORTHOTREE_DEPENDENT_TYPES(Base)                         \
  using EA = Base::EA;                                          \
  using GA = Base::GA;                                          \
  using CONFIG = Base::CONFIG;                                  \
  using FloatGA = Base::FloatGA;                                \
  using NodeVector = Base::NodeVector;                          \
  using NodeBox = Base::NodeBox;                                \
                                                                \
  using TScalar = typename GA::Scalar;                          \
  using TFloatScalar = typename GA::FloatScalar;                \
  using TVector = typename GA::Vector;                          \
  using TBox = typename GA::Box;                                \
  using TRay = typename GA::Ray;                                \
  using TPlane = typename GA::Plane;                            \
                                                                \
  using EntityContainerView = typename EA::EntityContainerView; \
  using EntityID = typename EA::EntityID;                       \
  using Entity = typename EA::Entity;                           \
  using EntityGeometry = typename EA::Geometry;                 \
                                                                \
  using ChildID = Base::ChildID
} // namespace OrthoTree


namespace OrthoTree
{
  namespace detail
  {
    template<typename T>
    struct SentinelMortonHash
    {
      std::size_t operator()(T code) const noexcept
      {
        if constexpr (std::is_integral_v<T> && sizeof(T) == 8)
        {
          if constexpr (sizeof(std::size_t) == 4)
          {
            uint32_t lo = static_cast<uint32_t>(code);
            uint32_t hi = static_cast<uint32_t>(code >> 32);
            uint32_t folded = lo ^ hi;
            folded ^= folded >> 16;
            folded *= 0x45d9f3bU;
            folded ^= folded >> 16;
            return static_cast<std::size_t>(folded);
          }
          else
          {
            auto x = static_cast<uint64_t>(code);
            x ^= x >> 30;
            x *= 0xbf58476d1ce4e5b9ULL;
            x ^= x >> 27;
            x *= 0x94d049bb133111ebULL;
            return static_cast<std::size_t>(x ^ (x >> 31));
          }
        }
        else if constexpr (std::is_integral_v<T> && sizeof(T) == 4)
        {
          auto x = static_cast<uint32_t>(code);
          x = ((x >> 16) ^ x) * 0x45d9f3bU;
          x = ((x >> 16) ^ x) * 0x45d9f3bU;
          x = (x >> 16) ^ x;
          return static_cast<std::size_t>(x);
        }
        else
        {
          return std::hash<T>{}(code);
        }
      }
    };

    template<std::size_t CHILD_NO, typename NodeID, typename ChildID, typename EntityID, typename Geometry, typename TFloatGA = void>
    class OrthoTreeNodeData
    {
    private:
      constexpr static auto IS_SPARSE_CHILDREN_CONTAINER = CHILD_NO > 8;

      constexpr static bool IS_BITSET_BASED_FLAGS = CHILD_NO > 64;
      using ChildFlags = std::conditional_t<(CHILD_NO > 32), uint64_t, std::conditional_t<(CHILD_NO > 8), uint32_t, uint8_t>>;
      using ChildIndex = std::conditional_t<IS_BITSET_BASED_FLAGS, std::vector<std::size_t>, ChildFlags>;

    public:
      using ChildContainer = std::conditional_t<IS_SPARSE_CHILDREN_CONTAINER, typename std::vector<NodeID>, detail::inplace_vector<NodeID, CHILD_NO>>;
      using EntityContainer = detail::MemoryResource<EntityID>::MemorySegment;

    private:
      ChildIndex m_childIndex = {};
      ChildContainer m_children = {};
      EntityContainer m_entities = {};

      Geometry m_geometry;

    private:
      static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

      template<typename TArchive, std::size_t CHILD_NO2, typename NodeID2, typename ChildID2, typename EntityID2, typename Geometry2, typename TFloatGA2>
      friend void serialize(TArchive& ar, OrthoTreeNodeData<CHILD_NO2, NodeID2, ChildID2, EntityID2, Geometry2, TFloatGA2>& node);

      template<typename TArchive, typename T, typename TNodes>
      friend void serialize(TArchive& ar, MemoryResource<T>& memoryResource, TNodes& nodes);

    public:
      explicit constexpr OrthoTreeNodeData() noexcept = default;

      constexpr Geometry const& GetGeometry() const noexcept { return m_geometry; }
      constexpr Geometry& GetGeometry() noexcept { return m_geometry; }

      void Clear() noexcept
      {
        m_childIndex = {};
        m_entities = {};
        m_children = {};
      }

    public: // Entity handling
      constexpr auto const& GetEntities() const noexcept { return m_entities.segment; }

      constexpr auto& GetEntities() noexcept { return m_entities.segment; }

      constexpr std::size_t GetEntitiesSize() const noexcept { return m_entities.segment.size(); }

      constexpr bool IsEntitiesEmpty() const noexcept { return m_entities.segment.empty(); }

      constexpr bool ContainsEntity(EntityID entityID) const noexcept
      {
        return std::find(m_entities.segment.begin(), m_entities.segment.end(), entityID) != m_entities.segment.end();
      }

      constexpr void ReplaceEntities(std::span<EntityID> entities) noexcept { m_entities.segment = std::move(entities); }

      constexpr bool RemoveEntity(EntityID entityID) noexcept
      {
        auto const endIteratorAfterRemove = std::remove(m_entities.segment.begin(), m_entities.segment.end(), entityID);
        if (endIteratorAfterRemove == m_entities.segment.end())
          return false; // id was not registered previously.

        // segment size decrease is handled by the memory resource
        return true;
      }

      constexpr void DecreaseEntityIDs([[maybe_unused]] EntityID removedEntityID) noexcept
      {
        if constexpr (std::is_integral_v<EntityID>)
        {
          for (auto& id : m_entities.segment)
            id -= removedEntityID < id;
        }
      }

      EntityContainer& GetEntitySegment() noexcept { return m_entities; }
      EntityContainer const& GetEntitySegment() const noexcept { return m_entities; }

    public: // Child handling
      constexpr void LinkChild(ChildID childID, NodeID nodeID) noexcept
      {
        std::size_t elementID = 0;
        bool shouldOverwrite = false;
        if constexpr (IS_BITSET_BASED_FLAGS)
        {
          auto const it = std::ranges::lower_bound(m_childIndex, static_cast<std::size_t>(childID));
          elementID = std::distance(m_childIndex.begin(), it);
          shouldOverwrite = elementID < m_childIndex.size() && m_childIndex[elementID] == childID;
          if (!shouldOverwrite)
            m_childIndex.insert(it, static_cast<std::size_t>(childID));
        }
        else
        {
          ChildFlags const childFlag = (ChildFlags{ 1 } << childID);
          ChildFlags const childMask = childFlag - ChildFlags{ 1 };
          elementID = std::popcount(ChildFlags(m_childIndex & childMask));
          shouldOverwrite = m_childIndex & childFlag;
          m_childIndex |= childFlag;
        }

        if (shouldOverwrite)
          m_children[elementID] = nodeID;
        else
          m_children.insert(m_children.begin() + elementID, nodeID);
      }

      constexpr NodeID GetChild(ChildID childID) noexcept
      {
        std::size_t elementID = 0;
        if constexpr (IS_BITSET_BASED_FLAGS)
        {
          auto const it = std::ranges::lower_bound(m_childIndex, static_cast<std::size_t>(childID));
          elementID = std::distance(m_childIndex.begin(), it);
        }
        else
        {
          ChildFlags const childFlag = (ChildFlags{ 1 } << childID);
          ChildFlags const childMask = childFlag - ChildFlags{ 1 };
          elementID = std::popcount(ChildFlags(m_childIndex & childMask));
        }

        return m_children[elementID];
      }

      constexpr bool HasChild(ChildID childID) const noexcept
      {
        if constexpr (IS_BITSET_BASED_FLAGS)
        {
          return std::ranges::binary_search(m_childIndex, static_cast<std::size_t>(childID));
        }
        else
        {
          return m_childIndex & (ChildFlags{ 1 } << childID);
        }
      }

      constexpr void UnlinkChild(ChildID childID) noexcept
      {
        std::size_t elementID = 0;
        if constexpr (IS_BITSET_BASED_FLAGS)
        {
          auto const it = std::ranges::lower_bound(m_childIndex, static_cast<std::size_t>(childID));
          elementID = std::distance(m_childIndex.begin(), it);
          m_childIndex.erase(it);
        }
        else
        {
          static_assert(std::unsigned_integral<ChildFlags>, "Incompatible type!");

          ChildFlags const childFlag = (ChildFlags{ 1 } << childID);
          ChildFlags const childMask = childFlag - ChildFlags{ 1 };
          elementID = std::popcount(ChildFlags(m_childIndex & childMask));
          m_childIndex &= ~childFlag;
        }

        m_children.erase(m_children.begin() + elementID);
      }

      constexpr bool IsAnyChildExist() const noexcept { return !m_children.empty(); }

      constexpr auto const& GetChildren() const noexcept { return m_children; }
    };
  } // namespace detail


  // Non-owning ortho-tree with dynamic storage for changing datasets.
  template<typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  class DynamicHashOrthoTreeCore : public OrthoTreeCoreBase<TEntityAdapter, TGeometryAdapter, TConfiguration>
  {
  public:
    using Base = OrthoTreeCoreBase<TEntityAdapter, TGeometryAdapter, TConfiguration>;
    ORTHOTREE_DEPENDENT_TYPES(Base);

  public:
    using SI = typename Base::SI;

    using NodeID = typename SI::NodeID;
    using NodeIDCR = typename SI::NodeIDCR;

  private:
    static_assert(std::is_trivially_copyable_v<EntityID>, "EntityID must be trivially copyable!");

    using NodeGeometry = std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None, std::monostate, typename Base::NodeGeometry>;

    using Node = detail::OrthoTreeNodeData<SI::CHILD_NO, NodeID, typename SI::ChildID, EntityID, NodeGeometry, FloatGA>;

    template<typename TData>
    using LinearNodeContainer = typename CONFIG::template UMapNodeContainer<NodeID, TData, detail::SentinelMortonHash<NodeID>>;

    template<typename TData>
    using NonLinearNodeContainer = typename CONFIG::template MapNodeContainer<NodeID, TData, bitset_arithmetic_compare>;

    template<typename TData>
    using NodeContainer = typename std::conditional_t<SI::IS_LINEAR_TREE, LinearNodeContainer<TData>, NonLinearNodeContainer<TData>>;

    using ReverseMapType = std::conditional_t<
      EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed,
      typename CONFIG::template ReverseMapKeyed<EntityID, NodeID, typename EA::Hash>,
      typename CONFIG::template ReverseMapIndexed<NodeID>>;
    using ReverseMap = std::conditional_t<CONFIG::USE_REVERSE_MAPPING, ReverseMapType, std::monostate>;

    using NodeValueType = std::pair<NodeID, Node>;
    using MutableNodeValue = std::decay_t<typename NodeContainer<Node>::value_type>*;

  public:
    using NodeValue = std::decay_t<typename NodeContainer<Node>::value_type> const*;

  private: // Member variables
    NodeContainer<Node> m_nodes;
    ReverseMap m_reverseMap;

    detail::MortonGridSpaceIndexing<GA, CONFIG::ALLOW_OUT_OF_SPACE_INSERTION, CONFIG::LOOSE_FACTOR, CONFIG::MAX_ALLOWED_DEPTH_ID> m_spaceIndexing;
    detail::MemoryResource<EntityID> m_memoryResource;

  private: // Serialization
    static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

    template<typename TArchive, typename TEntityAdapter_, typename TGeometryAdapter_, typename TConfiguration_>
    friend void serialize(TArchive& ar, DynamicHashOrthoTreeCore<TEntityAdapter_, TGeometryAdapter_, TConfiguration_>& core);

  public: // Constructors
    // Default constructor. Requires InitBase call before usage.
    constexpr DynamicHashOrthoTreeCore() = default;

    constexpr DynamicHashOrthoTreeCore(DynamicHashOrthoTreeCore&&) = default;
    constexpr DynamicHashOrthoTreeCore& operator=(DynamicHashOrthoTreeCore&&) = default;

    // Initialize the base octree structure
    constexpr DynamicHashOrthoTreeCore(
      TBox const& boxSpace,
      depth_t maxDepthID,
      std::size_t maxElementNo = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      std::size_t estimatedEntityNo = detail::MemoryResource<EntityID>::DEFAULT_PAGE_SIZE)
    {
      InitBase(detail::ConvertBox<FloatGA, GA>(boxSpace), maxDepthID, maxElementNo, estimatedEntityNo);
    }

    // Initialize the base octree structure with entity collection
    template<typename TExecMode = SeqExec>
    explicit DynamicHashOrthoTreeCore(
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIDIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
    {
      [[maybe_unused]] auto isSuccessfullyInsertedAllElements =
        Create(entities, maxDepthIDIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
      assert(isSuccessfullyInsertedAllElements);
    }

    // Initialize the base octree structure with entity collection and parallel tree-building option
    template<typename TExecMode>
    DynamicHashOrthoTreeCore(
      TExecMode execMode,
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIDIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
    {
      [[maybe_unused]] auto isSuccessfullyInsertedAllElements =
        Create(entities, maxDepthIDIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
      assert(isSuccessfullyInsertedAllElements);
    }

    DynamicHashOrthoTreeCore(DynamicHashOrthoTreeCore const& other)
    : Base(other)
    , m_nodes(other.m_nodes)
    , m_reverseMap(other.m_reverseMap)
    , m_spaceIndexing(other.m_spaceIndexing)
    {
      auto segments = std::vector<typename detail::MemoryResource<EntityID>::MemorySegment*>(m_nodes.size());
      std::size_t i = 0;
      for (auto& [key, node] : m_nodes)
      {
        segments[i] = &node.GetEntitySegment();
        ++i;
      }
      other.m_memoryResource.Clone(m_memoryResource, segments);
    }

    DynamicHashOrthoTreeCore& operator=(DynamicHashOrthoTreeCore const& other)
    {
      if (this == &other)
        return *this;

      Base::operator=(other);

      m_nodes = other.m_nodes;
      m_reverseMap = other.m_reverseMap;
      m_spaceIndexing = other.m_spaceIndexing;

      // using MR = detail::MemoryResource<EntityID>;
      auto segments = std::vector<typename detail::MemoryResource<EntityID>::MemorySegment*>(m_nodes.size());
      std::size_t i = 0;
      for (auto& [key, node] : m_nodes)
      {
        segments[i] = &node.GetEntitySegment();
        ++i;
      }
      other.m_memoryResource.Clone(m_memoryResource, segments);
      return *this;
    }

  public:
    constexpr TBox GetBox() const noexcept
    {
      if (m_nodes.empty())
        return GA::MakeBox();

      auto box = GA::MakeBox();

      auto const& minPoint = [&]() -> decltype(auto) {
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
          return Base::GetTreeBoxNominalMinPoint();
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
        {
          auto const rootIt = m_nodes.find(GetRootNodeID());
          ORTHOTREE_CRASH_IF(rootIt == m_nodes.end(), "Root node does not exist!");
          return rootIt->second.GetGeometry();
        }
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
            return Base::GetTreeBoxRealMinPoint();
          else
            return Base::GetTreeBoxNominalMinPoint();
        }
      }();

      auto const& size = [&]() -> decltype(auto) {
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
          return Base::GetTreeBoxNominalSize();
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
          return Base::GetNodeSize(0);
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
            return Base::GetTreeBoxRealSize();
          else
            return Base::GetTreeBoxNominalSize();
        }
      }();

      detail::static_for<GA::DIMENSION_NO>([&](auto dimensionID) {
        auto const minC = FloatGA::GetPointC(minPoint, dimensionID);
        GA::SetBoxMinC(box, dimensionID, static_cast<TScalar>(minC));
        GA::SetBoxMaxC(box, dimensionID, static_cast<TScalar>(minC + FloatGA::GetPointC(size, dimensionID)));
      });

      return box;
    }

  private:
    MutableNodeValue GetMutableNodeValue(NodeIDCR nodeID) noexcept { return &(*m_nodes.find(nodeID)); }
    MutableNodeValue GetMutableRootNodeValue() noexcept { return GetMutableNodeValue(GetRootNodeID()); }

    // Node interface
#ifdef ORTHOTREE__PUBLIC_NODE_INTERFACE
  public:
#else
  protected:
#endif

    static NodeID GetRootNodeID() noexcept { return SI::GetRootKey(); }
    static NodeID GetNoneNodeID() noexcept { return SI::GetNoneKey(); }

    constexpr auto const& GetNodes() const noexcept { return m_nodes; }
    constexpr std::size_t GetNodeCount() const noexcept { return m_nodes.size(); }
    bool HasNode(NodeIDCR key) const noexcept { return m_nodes.contains(key); }
    auto const& GetNode(NodeIDCR key) const noexcept
    {
      auto const it = m_nodes.find(key);
      ORTHOTREE_CRASH_IF(it == m_nodes.end(), "Node does not exist!");
      return it->second;
    }

    NodeValue GetNodeValue(NodeIDCR nodeID) const noexcept { return &(*m_nodes.find(nodeID)); }
    NodeValue GetRootNodeValue() const noexcept
    {
      assert(
        m_nodes.contains(GetRootNodeID()) &&
        "Root node does not exist! Non-default Constructor, Init() or Create() must be called first to create root node.");
      return GetNodeValue(GetRootNodeID());
    }


    // Get EntityIDs of the node
    constexpr auto const& GetNodeEntities(NodeValue nodeValue) const noexcept { return nodeValue->second.GetEntities(); }

    // Get EntityIDs number of the node
    constexpr std::size_t GetNodeEntityCount(NodeValue nodeValue) const noexcept { return nodeValue->second.GetEntitiesSize(); }

    // Get Node min-point
    constexpr decltype(auto) GetNodeMinPoint(NodeValue nodeValue) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (nodeValue->first == GetRootNodeID())
            return NodeVector(Base::GetTreeBoxRealMinPoint());
        }

        auto const nodeCenter = m_spaceIndexing.CalculateNodeCenter(nodeValue->first);
        auto const depthID = SI::GetDepthID(nodeValue->first);
        auto const& nodeHalfSize = Base::GetNodeSize(depthID + 1);

        return FloatGA::Subtract(nodeCenter, nodeHalfSize);
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
        return nodeValue->second.GetGeometry();
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
        return nodeValue->second.GetGeometry().minPoint;
      else
        static_assert(false, "Unsupported node geometry storage!");
    }

    // Get Node size
    constexpr decltype(auto) GetNodeSize(NodeValue nodeValue) const noexcept
    {
      auto const depthID = SI::GetDepthID(nodeValue->first);
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
        return Base::GetNodeSize(depthID);
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
        return nodeValue->second.GetGeometry().size;
      else
        static_assert(false, "Unsupported node geometry storage!");
    }

    // Get Child Node IDs
    constexpr decltype(auto) GetNodeChildren(NodeValue nodeValue) const noexcept { return nodeValue->second.GetChildren(); }

    // Get Node box
    constexpr NodeBox GetNodeBox(NodeValue nodeValue) const noexcept
    {
      auto const& minPoint = GetNodeMinPoint(nodeValue);
      return FloatGA::MakeBox(minPoint, FloatGA::Add(minPoint, GetNodeSize(nodeValue)));
    }

    // Is the node has any entity
    constexpr bool IsNodeEntitiesEmpty(NodeValue nodeValue) const noexcept { return nodeValue->second.IsEntitiesEmpty(); }

  protected:
    constexpr void AddNodeEntity(MutableNodeValue nodeValue, EntityID newEntity)
    {
      m_memoryResource.IncreaseSegment(nodeValue->second.GetEntitySegment(), 1);
      nodeValue->second.GetEntities().back() = std::move(newEntity);
      UpdateReverseMap(newEntity, nodeValue->first);
    }

    constexpr bool RemoveNodeEntity(Node& node, EntityID entity)
    {
      auto const isRemoved = node.RemoveEntity(entity);
      if (isRemoved)
        m_memoryResource.DecreaseSegment(node.GetEntitySegment(), 1);

      return isRemoved;
    }

    constexpr void ClearNodeEntities(Node& node)
    {
      auto& ms = node.GetEntitySegment();
      m_memoryResource.DecreaseSegment(ms, ms.segment.size());
    }

    constexpr void ResizeNodeEntities(Node& node, std::size_t size)
    {
      auto& ms = node.GetEntitySegment();
      m_memoryResource.DecreaseSegment(ms, ms.segment.size() - size);
    }

    constexpr void InitNodeGeometry([[maybe_unused]] auto* nodeValue) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        auto const nodeCenter = m_spaceIndexing.CalculateNodeCenter(nodeValue->first);
        auto const depthID = SI::GetDepthID(nodeValue->first);
        auto const& nodeHalfSize = Base::GetNodeSize(depthID + 1);

        nodeValue->second.GetGeometry() = FloatGA::Subtract(nodeCenter, nodeHalfSize);
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        nodeValue->second.GetGeometry() =
          NodeGeometry{ .minPoint = FloatGA::MakePointFilled(std::numeric_limits<TFloatScalar>::max()), .size = FloatGA::MakePoint() };
      }
    }

    bool IsNodeGeometryInitialized(NodeGeometry const& nodeGeometry) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto& [minPoint, _] = nodeGeometry;
        return FloatGA::GetPointC(minPoint, 0) != std::numeric_limits<TFloatScalar>::max();
      }
      else
      {
        return true;
      }
    }

    constexpr NodeValueType CreateNode(NodeIDCR nodeID) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        return NodeValueType{ nodeID, Node() };
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto nodeValue = NodeValueType{ nodeID, Node() };
        InitNodeGeometry(&nodeValue);
        return nodeValue;
      }
      else
      {
        static_assert(false, "Unsupported node geometry storage!");
      }
    }

  private:
    constexpr void InitBase(
      NodeBox const& boxSpace, depth_t maxDepthID, std::size_t maxElementNo, std::size_t estimatedEntityNo = detail::MemoryResource<EntityID>::DEFAULT_PAGE_SIZE)
    {
      m_spaceIndexing =
        detail::MortonGridSpaceIndexing<GA, CONFIG::ALLOW_OUT_OF_SPACE_INSERTION, CONFIG::LOOSE_FACTOR, CONFIG::MAX_ALLOWED_DEPTH_ID>(maxDepthID, boxSpace);
      Base::InitBase(m_spaceIndexing.GetMinPoint(), m_spaceIndexing.GetSize(), maxDepthID, maxElementNo);

      ORTHOTREE_CRASH_IF(
        !m_nodes.empty(), "To build/setup/create the tree, use the Create() [recommended] or Init() function. If an already built tree is wanted to be reset, use the Reset() function before Init().");

      m_nodes.emplace(CreateNode(GetRootNodeID()));
      m_memoryResource.Init(estimatedEntityNo);
    }

  public: // Main service functions
    // Alternative creation mode (instead of Create), Init then Insert items into leafs one by one. NOT RECOMMENDED.
    constexpr void Init(
      TBox const& box,
      depth_t maxDepthID,
      std::size_t maxElementNo = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      std::size_t estimatedEntityNo = detail::MemoryResource<EntityID>::DEFAULT_PAGE_SIZE)
    {
      InitBase(detail::ConvertBox<FloatGA, GA>(box), maxDepthID, maxElementNo, estimatedEntityNo);
    }

  private: // Build
    using LocationIterator = typename detail::zip_view<std::vector<typename SI::Location>, std::span<EntityID>>::iterator;

    struct NodeProcessingData
    {
      NodeValueType NodeInstance;
      LocationIterator EndLocationIt;
    };
    template<bool ARE_LOCATIONS_SORTED>
    constexpr void ProcessNode(depth_t depthID, LocationIterator& locationIt, NodeProcessingData& nodeProcessingData)
    {
      auto& [node, endLocationIt] = nodeProcessingData;

      auto const subtreeEntityNo = detail::size(locationIt, endLocationIt);
      if (subtreeEntityNo == 0)
        return;

      auto nodeEntityNo = subtreeEntityNo;
      auto stuckedEndLocationIt = endLocationIt;
      if (subtreeEntityNo > Base::GetMaxElementNum() && depthID < Base::GetMaxDepthID())
      {
        auto const isNonRefinable = [depthID](auto const& location) {
          auto const d = location.GetFirst().GetDepthID();
          return d == depthID;
        };

        if constexpr (ARE_LOCATIONS_SORTED)
          stuckedEndLocationIt = std::partition_point(locationIt, endLocationIt, isNonRefinable);
        else
          stuckedEndLocationIt = std::partition(locationIt, endLocationIt, isNonRefinable);

        nodeEntityNo = std::size_t(std::distance(locationIt, stuckedEndLocationIt));
      }

      if (nodeEntityNo == 0)
        return;

      node.second.ReplaceEntities(std::span(locationIt.GetSecond(), stuckedEndLocationIt.GetSecond()));

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        for (auto it = locationIt.GetSecond(); it != stuckedEndLocationIt.GetSecond(); ++it)
          detail::set(m_reverseMap, *it, node.first);
      }

      locationIt += nodeEntityNo;
    }

    template<bool ARE_LOCATIONS_SORTED>
    constexpr void CreateProcessingData(
      depth_t examinedLevelID,
      SI::ChildKeyGenerator const& keyGenerator,
      LocationIterator const& locationIt,
      NodeProcessingData& parentNodeProcessingData,
      NodeProcessingData& nodeProcessingData) const noexcept
    {
      auto const childChecker = typename SI::ChildCheckerFixedDepth(examinedLevelID, (*locationIt).GetFirst().GetLocationID());
      auto const childID = childChecker.GetChildID(examinedLevelID);
      auto childKey = keyGenerator.GetChildNodeKey(childID);

      parentNodeProcessingData.NodeInstance.second.LinkChild(childID, childKey);
      if constexpr (ARE_LOCATIONS_SORTED)
      {
        nodeProcessingData.EndLocationIt = std::partition_point(locationIt, parentNodeProcessingData.EndLocationIt, [&](auto const& location) {
          return childChecker.Test(location.GetFirst().GetLocationID());
        });
      }
      else
      {
        nodeProcessingData.EndLocationIt = std::partition(locationIt, parentNodeProcessingData.EndLocationIt, [&](auto const& location) {
          return childChecker.Test(location.GetFirst().GetLocationID());
        });
      }

      nodeProcessingData.NodeInstance = CreateNode(childKey);
    }

    // Build the tree in depth-first order
    template<bool ARE_LOCATIONS_SORTED, typename TResulEntityContainerView>
    constexpr void BuildSubtree(
      LocationIterator const& rootBeginLocationIt, LocationIterator const& rootEndLocationIt, NodeValueType&& rootNode, TResulEntityContainerView& nodes)
    {
      auto nodeStack = std::vector<NodeProcessingData>(Base::GetDepthNo());
      nodeStack[0] = NodeProcessingData{ std::move(rootNode), rootEndLocationIt };

      auto locationIt = rootBeginLocationIt;
      auto constexpr exitDepthID = depth_t(-1);
      for (depth_t depthID = 0; depthID != exitDepthID;)
      {
        if (!nodeStack[depthID].NodeInstance.second.IsAnyChildExist())
        {
          ProcessNode<ARE_LOCATIONS_SORTED>(depthID, locationIt, nodeStack[depthID]);
        }

        auto const isEntitesProcessed = locationIt == nodeStack[depthID].EndLocationIt;

        if (isEntitesProcessed || depthID == Base::GetMaxDepthID())
        {
          detail::emplace(nodes, std::move(nodeStack[depthID].NodeInstance));
          --depthID;
          continue;
        }

        ++depthID;
        auto const examinedLevelID = this->GetExaminationLevelID(depthID);
        auto const keyGenerator = typename SI::ChildKeyGenerator(nodeStack[depthID - 1].NodeInstance.first);
        CreateProcessingData<ARE_LOCATIONS_SORTED>(examinedLevelID, keyGenerator, locationIt, nodeStack[depthID - 1], nodeStack[depthID]);
      }
    }

  public: // Create
    // Create
    template<typename TExecMode = SeqExec, bool ARE_ENTITIES_SURELY_IN_MODELSPACE = false>
    bool Create(
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
    {
      auto const entityNo = entities.size();
      auto const boxSpace = boxSpaceOptional ? detail::ConvertBox<FloatGA, GA>(*boxSpaceOptional)
                                             : (entityNo > 0 ? Base::ComputeBoundingBox(entities) : FloatGA::MakeBox());

      constexpr depth_t MAX_DEPTH_LIMIT = std::min(CONFIG::MAX_ALLOWED_DEPTH_ID, SI::MAX_THEORETICAL_DEPTH_ID);
      auto const maxDepthID = (!maxDepthIn || maxDepthIn == depth_t{})
                              ? detail::EstimateMaxDepth<GA::DIMENSION_NO, MAX_DEPTH_LIMIT>(entityNo, maxElementNoInNode)
                              : *maxDepthIn;
      InitBase(boxSpace, maxDepthID, maxElementNoInNode, entityNo);

      if (entityNo == 0)
        return true;


      if constexpr (CONFIG::USE_REVERSE_MAPPING)
        detail::resize(m_reverseMap, entityNo);

      auto mortonIDs = std::vector<typename SI::Location>(entityNo);
      auto entityIDsSegment = m_memoryResource.AllocatePrimary(entityNo);
      auto entityIDsView = entityIDsSegment.segment;

      auto locationsZip = detail::zip_view(mortonIDs, entityIDsView);
      using Location = decltype(locationsZip)::iterator::value_type;

      ORTHOTREE_EXEC_POL_DEF(epf); // GCC 11.3
      std::transform(ORTHOTREE_EXEC_POL_ADD(epf) entities.begin(), entities.end(), locationsZip.begin(), [&](auto const& entity) -> Location {
        return { m_spaceIndexing.GetLocation(EA::GetGeometry(entity)), EA::GetEntityID(entities, entity) };
      });

      bool outOfSpace = false;
      auto endIt = locationsZip.end();
      if constexpr (!ARE_ENTITIES_SURELY_IN_MODELSPACE && !CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        endIt = std::partition(locationsZip.begin(), endIt, [](auto const& element) { return element.GetFirst().GetDepthID() != INVALID_DEPTH; });
        outOfSpace = endIt != locationsZip.end();
        if (outOfSpace)
        {
          assert(entityIDsSegment.pageID == detail::PRIMARY_PAGEID);
          auto const droppedSegment = typename detail::MemoryResource<EntityID>::MemorySegment{
            entityIDsSegment.pageID, std::span<EntityID>(endIt.GetSecond(), static_cast<std::size_t>(std::distance(endIt, locationsZip.end())))
          };
          m_memoryResource.Deallocate(droppedSegment);
        }
      }

      constexpr bool ARE_LOCATIONS_SORTED = std::is_same_v<TExecMode, ExecutionTags::Parallel>;
      if constexpr (ARE_LOCATIONS_SORTED)
      {
        ORTHOTREE_EXEC_POL_DEF(eps); // GCC 11.3
        std::sort(ORTHOTREE_EXEC_POL_ADD(eps) locationsZip.begin(), endIt, [](Location const& l, Location const& r) { return l.first < r.first; });
      }

      auto rootNode = *m_nodes.begin();
      m_nodes.clear();
      detail::reserve(m_nodes, detail::EstimateNodeNumber<GA::DIMENSION_NO, MAX_DEPTH_LIMIT>(entityNo, maxDepthID, maxElementNoInNode));
      BuildSubtree<ARE_LOCATIONS_SORTED>(locationsZip.begin(), endIt, std::move(rootNode), m_nodes);

      if (endIt != locationsZip.begin())
      {
        if (boxSpaceOptional && !ARE_ENTITIES_SURELY_IN_MODELSPACE)
          InitializeRootNodeBox(entities);
        else
          InitializeSubtreeMinimalNodeGeometry(GetMutableRootNodeValue(), entities);
      }

      return !outOfSpace;
    }

    // Create
    template<typename TExecMode = SeqExec, bool ARE_ENTITIES_SURELY_IN_MODELSPACE = false>
    static bool Create(
      DynamicHashOrthoTreeCore& tree,
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
    {
      return tree.Create<TExecMode, ARE_ENTITIES_SURELY_IN_MODELSPACE>(entities, maxDepthIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
    }


  private:
    template<typename TOnNewLcaNode = std::monostate>
    void LinkOrphanNodes(std::vector<NodeID>&& orphanNodes, TOnNewLcaNode&& onNewLcaNode = {})
    {
      for (std::size_t i = 0; i < orphanNodes.size(); ++i)
      {
        auto const orphanNodeID = orphanNodes[i];
        auto& [parentNodeID, parentNode] = *GetParentIt(orphanNodeID);
        auto const childID = SI::GetNonDirectChildID(parentNodeID, orphanNodeID);

        if (parentNode.HasChild(childID))
        {
          auto const childNodeID = parentNode.GetChild(childID);
          auto const lcaNodeID = SI::GetLowestCommonAncestor(childNodeID, orphanNodeID);
          parentNode.LinkChild(childID, lcaNodeID);

          if (orphanNodeID == lcaNodeID)
          {
            auto orphanNodeIt = m_nodes.find(orphanNodeID);
            ORTHOTREE_CRASH_IF(orphanNodeIt == m_nodes.end(), "Orphan node does not exist!");
            auto& orphanNode = orphanNodeIt->second;
            auto const childIDOfOrphanNode = SI::GetNonDirectChildID(orphanNodeID, childNodeID);
            if (orphanNode.HasChild(childIDOfOrphanNode))
              orphanNodes.push_back(orphanNode.GetChild(childIDOfOrphanNode));

            orphanNode.LinkChild(childIDOfOrphanNode, childNodeID);
          }
          else
          {
            auto [lcaIt, _] = m_nodes.try_emplace(lcaNodeID);
            InitNodeGeometry(&*lcaIt);
            auto& lcaNode = lcaIt->second;
            lcaNode.LinkChild(SI::GetNonDirectChildID(lcaNodeID, childNodeID), childNodeID);
            lcaNode.LinkChild(SI::GetNonDirectChildID(lcaNodeID, orphanNodeID), orphanNodeID);
          }

          if constexpr (!std::is_same_v<std::remove_cvref_t<TOnNewLcaNode>, std::monostate>)
            onNewLcaNode(lcaNodeID);
        }
        else
        {
          parentNode.LinkChild(childID, orphanNodeID);
        }
      }
    }

    struct BulkEntityLocation
    {
      typename SI::Location location;
      EntityID id;
    };

    template<bool ROUTE_INTO_EXISTING_TREE, typename TOnNodeTouched, typename TOnNewLcaNode = std::monostate>
    void InsertEntityLocations(std::span<BulkEntityLocation> buffer, TOnNodeTouched&& onNodeTouched, TOnNewLcaNode&& onNewLcaNode = {})
    {
      using IndexT = storage_index_t;
      constexpr bool IS_ELEMENT_DEPTH_SPECIFIC = (EA::GEOMETRY_TYPE != GeometryType::Point);
      constexpr dim_t DIMENSION_NO = GA::DIMENSION_NO;
      // Performance note: keep kSortThreshold >= 1024; lowering it (e.g. to 256) triggers radix partitioning on
      // N ~= 1,000 batches where a single cache-local std::sort is >2x faster.
      constexpr IndexT kSortThreshold = 1024;

      using Location = typename SI::Location;
      using LowestCommonAncestorCalculator = typename SI::template LowestCommonAncestorCalculator<IS_ELEMENT_DEPTH_SPECIFIC>;

      struct WorkItem
      {
        IndexT begin;
        IndexT end;
        uint32_t bitsRemaining;
        Location location;
      };

      auto const entryCount = static_cast<IndexT>(buffer.size());
      if (entryCount == 0)
        return;

      auto const maxDepthID = Base::GetMaxDepthID();
      auto const maxElementNo = Base::GetMaxElementNum();

      // Configurable digit width.
      // Performance note: considering 32 KiB L1D (512 cache lines) and 64-entry L1 DTLB, 3D must stay at 6 bits
      // (64 buckets). Using 9 bits (512 buckets) may look faster around N = 10k (fits in L2) but causes severe
      // L1/TLB thrashing at N = 1M (~3x regression on Point Insert__Bulk).
      constexpr uint32_t kRadixBits = DIMENSION_NO > 16 ? 6u : (DIMENSION_NO > 8 ? 8u : (8 / DIMENSION_NO) * DIMENSION_NO);
      constexpr uint32_t kRadixMaxSize = 1u << kRadixBits;

      auto const totalBits = static_cast<uint32_t>(maxDepthID * DIMENSION_NO);

      // In-place partition of buffer[begin..end) using bits [shift, shift+numBits).
      auto bucketSort = [&](auto& activeBuckets, auto& histogram, auto& offsets, auto& data, auto const& GetBucketID) {
        auto leaderBucketIt = activeBuckets.begin();
        uint32_t leaderBucketID = 0;
        IndexT leaderBucketEndIdx = 0;
        IndexT fromIdx = 0;
        for (;;)
        {
          if (fromIdx == leaderBucketEndIdx)
          {
            leaderBucketID = *leaderBucketIt;
            ++leaderBucketIt;
            if (leaderBucketIt == activeBuckets.end())
              break;

            if (histogram[leaderBucketID] == 0)
              continue;

            fromIdx = offsets[leaderBucketID];
            leaderBucketEndIdx = fromIdx + histogram[leaderBucketID];
            histogram[leaderBucketID] = 0;
          }

          auto bucketID = GetBucketID(data[fromIdx].location.GetLocationID());
          if (leaderBucketID == bucketID)
          {
            ++fromIdx;
          }
          else
          {
            std::swap(data[fromIdx], data[offsets[bucketID]]);

            ++offsets[bucketID];
            --histogram[bucketID];
          }
        }
      };

      // Computes per-bucket LCA fold during histogram pass (zero extra scan).
      auto const radixPartition = [&](IndexT begin, IndexT end, uint32_t bitsToTest, auto& workStack) {
        uint32_t const numBits = std::min(kRadixBits, bitsToTest);
        uint32_t const radixShift = bitsToTest - numBits;
        uint32_t const radixMask = (1u << numBits) - 1;

        auto const GetBucketID = [radixShift, radixMask](SI::LocationIDCR key) noexcept -> uint32_t {
          if constexpr (SI::IS_LINEAR_TREE)
            return static_cast<uint32_t>(key >> radixShift) & radixMask;
          else
            return static_cast<uint32_t>(((key >> radixShift) & typename SI::LocationID(radixMask)).to_ulong());
        };

        // Histogram + active bucket tracking + per-bucket LCA fold
        auto histogram = std::array<IndexT, kRadixMaxSize>{};
        auto activeBuckets = Partitioning::flagset<kRadixMaxSize>{};
        auto bucketFolds = std::array<LowestCommonAncestorCalculator, kRadixMaxSize>{};

        for (IndexT i = begin; i < end; ++i)
        {
          auto const& loc = buffer[i].location;
          auto const b = GetBucketID(loc.GetLocationID());
          if (histogram[b] == 0)
            bucketFolds[b] = LowestCommonAncestorCalculator(loc);
          else
            bucketFolds[b].Add(loc);

          ++histogram[b];
          activeBuckets.set(b);
        }

        // Prefix sum (only active buckets)
        auto offsets = std::array<IndexT, kRadixMaxSize>{};
        IndexT sum = begin;
        for (auto b : activeBuckets)
        {
          offsets[b] = sum;
          sum += histogram[b];

          auto location = bucketFolds[b].GetLocation(Base::GetMaxDepthID());

          auto const levelID = Base::GetMaxDepthID() - location.GetDepthID();
          workStack.push_back({ offsets[b], sum, std::min(levelID * DIMENSION_NO, radixShift), location });
        }

        if (activeBuckets.size() == 1)
          return;

        bucketSort(activeBuckets, histogram, offsets, buffer, GetBucketID);
      };

      auto orphanNodes = std::vector<NodeID>{};

      auto const placeSingleEntity = [&](BulkEntityLocation const& entity) {
        auto const targetNodeID = m_spaceIndexing.GetNodeID(entity.location);
        auto nodeIt = GetNodeIt(m_nodes, targetNodeID);
        assert(nodeIt != m_nodes.end());

        NodeID destNodeID = nodeIt->first;
        if (destNodeID != targetNodeID && nodeIt->second.IsAnyChildExist())
        {
          auto const childID = SI::GetNonDirectChildID(destNodeID, targetNodeID);
          if (nodeIt->second.HasChild(childID))
          {
            auto const existingChildNodeID = nodeIt->second.GetChild(childID);
            auto const lcaNodeID = SI::GetLowestCommonAncestor(existingChildNodeID, targetNodeID);
            destNodeID = (lcaNodeID == targetNodeID) ? targetNodeID : SI::GetDirectChildNodeID(lcaNodeID, targetNodeID);
          }
          else
          {
            destNodeID = SI::GetDirectChildNodeID(destNodeID, targetNodeID);
          }

          auto [destIt, isInserted] = m_nodes.try_emplace(destNodeID);
          if (isInserted)
          {
            orphanNodes.push_back(destNodeID);
            InitNodeGeometry(&*destIt);
          }
          nodeIt = destIt;
        }

        auto const existingElementNum = nodeIt->second.GetEntitiesSize();
        onNodeTouched(entity.location, nodeIt->first, existingElementNum);
        AddNodeEntity(&*nodeIt, entity.id);
      };

      // Emit range as a single node using precomputed LCA fold. Zero scan.
      auto const emitCluster = [&](IndexT begin, IndexT end, Location const& location) {
        auto const elementNum = static_cast<std::size_t>(end - begin);
        if (elementNum == 0)
          return;

        if constexpr (ROUTE_INTO_EXISTING_TREE)
        {
          if (elementNum <= maxElementNo)
          {
            auto const clusterNodeID = m_spaceIndexing.GetNodeID(location);
            if (auto existingIt = m_nodes.find(clusterNodeID); existingIt != m_nodes.end())
            {
              if (existingIt->second.IsAnyChildExist())
              {
                for (IndexT i = begin; i < end; ++i)
                  placeSingleEntity(buffer[i]);
                return;
              }
            }
            else if (clusterNodeID != GetRootNodeID())
            {
              auto const parentIt = GetParentIt(clusterNodeID);
              if (parentIt != m_nodes.end())
              {
                if (parentIt->second.IsAnyChildExist())
                {
                  auto const childID = SI::GetNonDirectChildID(parentIt->first, clusterNodeID);
                  if (parentIt->second.HasChild(childID))
                  {
                    for (IndexT i = begin; i < end; ++i)
                      placeSingleEntity(buffer[i]);
                    return;
                  }
                }
                else if (parentIt->second.GetEntitiesSize() + elementNum <= maxElementNo)
                {
                  auto& entitySegment = parentIt->second.GetEntitySegment();
                  auto const existingElementNum = entitySegment.segment.size();
                  onNodeTouched(location, parentIt->first, existingElementNum);
                  m_memoryResource.IncreaseSegment(entitySegment, elementNum);

                  for (std::size_t i = 0; i < elementNum; ++i)
                    entitySegment.segment[existingElementNum + i] = buffer[begin + i].id;

                  if constexpr (CONFIG::USE_REVERSE_MAPPING)
                  {
                    for (std::size_t i = 0; i < elementNum; ++i)
                      UpdateReverseMap(buffer[begin + i].id, parentIt->first);
                  }
                  return;
                }
              }
            }
          }
        }

        auto nodeID = m_spaceIndexing.GetNodeID(location);
        auto [it, isInserted] = m_nodes.try_emplace(nodeID);
        auto& entitySegment = it->second.GetEntitySegment();
        auto existingElementNum = entitySegment.segment.size();
        onNodeTouched(location, nodeID, existingElementNum);

        if (isInserted)
        {
          orphanNodes.push_back(nodeID);
          InitNodeGeometry(&*it);
          entitySegment = m_memoryResource.Allocate(elementNum);
        }
        else
          m_memoryResource.IncreaseSegment(entitySegment, elementNum);

        for (std::size_t i = 0; i < elementNum; ++i)
          entitySegment.segment[existingElementNum + i] = buffer[begin + i].id;

        // Update reverse map
        if constexpr (CONFIG::USE_REVERSE_MAPPING)
        {
          for (std::size_t i = 0; i < elementNum; ++i)
            UpdateReverseMap(buffer[begin + i].id, nodeID);
        }
      };

      // Linear walk over pre-sorted buffer[begin..end), emits tree nodes.
      auto const emitSortedRange = [&](IndexT begin, IndexT end) {
        IndexT clusterBegin = begin;
        while (clusterBegin < end)
        {
          auto lcah = LowestCommonAncestorCalculator(buffer[clusterBegin].location);

          IndexT clusterEnd = clusterBegin + 1;
          while (clusterEnd < end)
          {
            auto newLcah = lcah;
            newLcah.Add(buffer[clusterEnd].location);

            auto const newDepthID = newLcah.GetLocation(maxDepthID).GetDepthID();
            auto const clusterSize = static_cast<std::size_t>(clusterEnd - clusterBegin + 1);

            if (clusterSize > maxElementNo && newDepthID < maxDepthID)
            {
              auto const curDepthID = lcah.GetLocation(maxDepthID).GetDepthID();
              if (newDepthID < curDepthID)
                break;
            }

            lcah = newLcah;
            ++clusterEnd;
          }
          auto const clusterLocation = lcah.GetLocation(maxDepthID);

          if constexpr (IS_ELEMENT_DEPTH_SPECIFIC)
          {
            auto const clusterDepthID = clusterLocation.GetDepthID();
            auto const clusterSize = static_cast<std::size_t>(clusterEnd - clusterBegin);

            if (clusterSize > maxElementNo && clusterDepthID < maxDepthID)
            {
              IndexT stuckEnd = clusterBegin;
              while (stuckEnd < clusterEnd && buffer[stuckEnd].location.GetDepthID() <= clusterDepthID)
              {
                ++stuckEnd;
              }

              if (stuckEnd < clusterEnd)
              {
                if (stuckEnd > clusterBegin)
                {
                  emitCluster(clusterBegin, stuckEnd, clusterLocation);
                  clusterBegin = stuckEnd;
                  continue;
                }
              }
            }
          }

          emitCluster(clusterBegin, clusterEnd, clusterLocation);
          clusterBegin = clusterEnd;
        }
      };

      if constexpr (ROUTE_INTO_EXISTING_TREE)
      {
        if (entryCount <= maxElementNo)
        {
          auto lcah = LowestCommonAncestorCalculator(buffer[0].location);
          for (IndexT i = 1; i < entryCount; ++i)
            lcah.Add(buffer[i].location);

          emitCluster(0, entryCount, lcah.GetLocation(maxDepthID));
          LinkOrphanNodes(std::move(orphanNodes), std::forward<TOnNewLcaNode>(onNewLcaNode));
          return;
        }
      }

      auto workStack = std::vector<WorkItem>{};
      workStack.reserve(64);
      workStack.push_back({ 0, entryCount, totalBits, SI::GetRootLocation() });

      while (!workStack.empty())
      {
        auto const w = workStack.back();
        workStack.pop_back();

        auto const elementNum = w.end - w.begin;
        if (elementNum == 0)
          continue;

        // Terminal: fits in one node -> emit directly using precomputed fold (zero scan)
        if (elementNum <= maxElementNo)
        {
          emitCluster(w.begin, w.end, w.location);
          continue;
        }

        // Size-based strategy: sort+walk if fits cache, else radix partition.
        // If bitsRemaining == 0, we can't partition further, so we MUST sort and walk.
        if (elementNum <= kSortThreshold || w.bitsRemaining == 0)
        {
          std::sort(buffer.begin() + w.begin, buffer.begin() + w.end, [](BulkEntityLocation const& a, BulkEntityLocation const& b) {
            return Location::template IsLess<IS_ELEMENT_DEPTH_SPECIFIC>(a.location, b.location);
          });
          emitSortedRange(w.begin, w.end);
        }
        else
        {
          radixPartition(w.begin, w.end, w.bitsRemaining, workStack);
        }
      }

      LinkOrphanNodes(std::move(orphanNodes), std::forward<TOnNewLcaNode>(onNewLcaNode));
    }

    template<typename TNewEntities, typename TExecMode = SeqExec>
    constexpr void UpdateNodeGeometry(
      [[maybe_unused]] std::vector<std::pair<typename SI::Location, std::size_t>> changedNodes,
      [[maybe_unused]] TNewEntities const& newEntities,
      [[maybe_unused]] std::size_t existingEntityNum,
      [[maybe_unused]] TExecMode execMode = {})
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        if (changedNodes.empty())
          return;

        std::sort(changedNodes.begin(), changedNodes.end(), [](auto const& lhs, auto const& rhs) {
          return SI::Location::template IsLess<true>(lhs.first, rhs.first);
        });
        auto const& changedNodesInDFS = changedNodes;

        // Performance note: when newEntities is already a contiguous range of EntityGeometry, index it directly
        // to avoid allocating and copying an entire temporary vector (up to tens of MB on large MBR bulk inserts).
        constexpr bool IS_CONTIGUOUS_GEOMETRY_RANGE = (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed) &&
                                                      std::is_convertible_v<std::ranges::range_value_t<decltype(newEntities)>, typename EA::Geometry>;
        constexpr bool IS_DIRECT_GEOMETRY_RANGE = IS_CONTIGUOUS_GEOMETRY_RANGE && std::ranges::contiguous_range<decltype(newEntities)> &&
                                                  std::is_same_v<std::remove_cvref_t<std::ranges::range_value_t<decltype(newEntities)>>, EntityGeometry>;

        auto entityGeometries = std::conditional_t<
          IS_DIRECT_GEOMETRY_RANGE,
          std::monostate,
          std::conditional_t<IS_CONTIGUOUS_GEOMETRY_RANGE, std::vector<EntityGeometry>, std::unordered_map<EntityID, EntityGeometry>>>{};

        if constexpr (!IS_DIRECT_GEOMETRY_RANGE)
        {
          detail::reserve(entityGeometries, detail::size(newEntities));

          ORTHOTREE_EXEC_POL_DEF(epu);
          if constexpr (IS_CONTIGUOUS_GEOMETRY_RANGE)
          {
            entityGeometries.resize(detail::size(newEntities));
            std::for_each(ORTHOTREE_EXEC_POL_ADD(epu) newEntities.begin(), newEntities.end(), [&](auto const& item) {
              entityGeometries[detail::getKeyPart(newEntities, item)] = item;
            });
          }
          else
          {
            std::for_each(newEntities.begin(), newEntities.end(), [&](auto const& item) {
              using T = std::remove_cvref_t<decltype(item)>;
              if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::is_convertible_v<T, typename EA::Entity>)
              {
                entityGeometries.try_emplace(EA::GetEntityID(item), EA::GetGeometry(item));
              }
              else if constexpr (requires(T v) {
                                   []<typename U>(U&& u) {
                                     auto [a, b] = u;
                                   }(v);
                                 })
              {
                auto const& [entityID, entityGeometry] = item;
                entityGeometries.try_emplace(static_cast<EntityID>(entityID), entityGeometry);
              }
              else
              {
                static_assert(false, "EntityID cannot be determined for non-keyed entities in a non-contiguous container.");
              }
            });
          }
        }

        auto getNewEntityGeometry = [&](EntityID id) -> EntityGeometry const& {
          if constexpr (IS_DIRECT_GEOMETRY_RANGE)
            return std::ranges::data(newEntities)[id - existingEntityNum];
          else if constexpr (IS_CONTIGUOUS_GEOMETRY_RANGE)
            return entityGeometries[id - existingEntityNum];
          else
            return entityGeometries.at(id);
        };

        // Reverse DFS order
        int changedNodesInDFSIndex = int(changedNodesInDFS.size() - 1);
        for (int i = changedNodesInDFSIndex; i >= 0; --i)
        {
          auto const& [location, beginID] = changedNodesInDFS[i];
          auto const nodeID = m_spaceIndexing.GetNodeID(location);
          auto lcaNodeID = i == 0 ? GetRootNodeID() : SI::GetLowestCommonAncestor(changedNodesInDFS[i - 1].first, location, Base::GetMaxDepthID());

          auto nodeIt = m_nodes.find(nodeID);

          auto const& entityIDs = GetNodeEntities(&*nodeIt);
          auto& nodeGeometry = nodeIt->second.GetGeometry();
          bool const isInitialized = IsNodeGeometryInitialized(nodeGeometry);

          bool nodeChanged = false;
          NodeBox nodeBox = FloatGA::MakeBox();
          if (isInitialized)
          {
            auto const& [minPoint, size] = nodeGeometry;
            nodeBox = FloatGA::MakeBox(minPoint, FloatGA::Add(minPoint, size));
          }
          else
          {
            nodeBox = FloatGA::MakeBoxInverted();
            nodeChanged = true;
          }

          auto const nodeBoxOriginal = nodeBox;
          for (auto it = std::next(entityIDs.begin(), beginID); it != entityIDs.end(); ++it)
            detail::UniteInBox<FloatGA, GA>(nodeBox, getNewEntityGeometry(*it));

          // it is possible that it is a new Parent node (LCA), it should update by all children
          for (auto const& childNodeID : GetNodeChildren(&*nodeIt))
            FloatGA::UniteBoxes(nodeBox, GetNodeBox(GetNodeValue(childNodeID)));

          nodeChanged = nodeChanged || !FloatGA::AreBoxesEqualExact(nodeBoxOriginal, nodeBox);
          if (nodeChanged)
            nodeIt->second.GetGeometry() = { FloatGA::GetBoxMinPoint(nodeBox), FloatGA::GetBoxSize(nodeBox) };

          NodeID workingNodeID = nodeID;
          NodeBox workingBox = nodeBox;
          while (nodeChanged && workingNodeID != GetRootNodeID())
          {
            auto parentNodeIt = GetParentIt(m_nodes, workingNodeID);
            auto const parentNodeID = parentNodeIt->first;
            auto parentNodeBox = GetNodeBox(&*parentNodeIt);
            auto const parentNodeBoxOriginal = parentNodeBox;

            FloatGA::UniteBoxes(parentNodeBox, workingBox);
            nodeChanged = !FloatGA::AreBoxesEqualExact(parentNodeBoxOriginal, parentNodeBox);

            if (nodeChanged)
              parentNodeIt->second.GetGeometry() = { FloatGA::GetBoxMinPoint(parentNodeBox), FloatGA::GetBoxSize(parentNodeBox) };

            if (parentNodeID == lcaNodeID || SI::GetDepthID(parentNodeID) < SI::GetDepthID(lcaNodeID))
              break;

            workingNodeID = parentNodeID;
            workingBox = parentNodeBox;
          }
        }
      }
    }

  public:
    // Insert entities into the octree. Returns true if all entities were inserted successfully, false otherwise.
    // Input: Accepted newEntities containers: std::span<EA::Geometry>, TContainer<[EA::EntityID, EA::Geometry]>, TContainer<EA:Entity>
    // Output: failedEntities contains the IDs of entities that were not inserted if there were any. (Only if CONFIG::ALLOW_OUT_OF_SPACE_INSERTION == false)
    template<typename TExecMode = SeqExec>
    bool Insert(auto&& newEntities, EA::EntityContainerView existingEntities, TExecMode execMode = {}, std::unordered_set<EntityID, typename EA::Hash>* failedEntities = nullptr)
      requires std::ranges::input_range<decltype(newEntities)> &&
               (std::convertible_to<std::ranges::range_value_t<decltype(newEntities)>, typename EA::Geometry> ||
                std::convertible_to<std::ranges::range_value_t<decltype(newEntities)>, typename EA::Entity> ||
                requires(std::ranges::range_value_t<decltype(newEntities)> v) { v.first; v.second; } ||
                requires(std::ranges::range_value_t<decltype(newEntities)> v) {
                  // Structured binding check that is less likely to trigger hard errors on arrays
                  []<typename U>(U&& u) { [[maybe_unused]]auto [a, b] = u; }(v);
                })
    {
      using Location = typename SI::Location;

      auto newEntityCount = newEntities.size();
      if (newEntityCount == 0)
        return true;

      auto const existingEntityNum = EA::GetEntityCount(existingEntities);

      // Morton code creation
      auto buffer = std::vector<BulkEntityLocation>(newEntityCount);
      ORTHOTREE_EXEC_POL_DEF(ept); // GCC 11.3
      std::transform(ORTHOTREE_EXEC_POL_ADD(ept) newEntities.begin(), newEntities.end(), buffer.begin(), [&](auto const& item) -> BulkEntityLocation {
        using T = std::remove_cvref_t<decltype(item)>;
        if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::is_convertible_v<T, typename EA::Entity>)
        {
          return { m_spaceIndexing.GetLocation(EA::GetGeometry(item)), EA::GetEntityID(item) };
        }
        else if constexpr (std::is_convertible_v<T, typename EA::Geometry> && std::ranges::contiguous_range<decltype(newEntities)>)
        {
          auto const entityID = static_cast<EntityID>(existingEntityNum + detail::getID(newEntities, item));
          return { m_spaceIndexing.GetLocation(item), entityID };
        }
        else if constexpr (requires(T v) {
                             []<typename U>(U&& u) {
                               auto [a, b] = u;
                             }(v);
                           })
        {
          auto const& [entityID, entityGeometry] = item;
          return { m_spaceIndexing.GetLocation(entityGeometry), static_cast<EntityID>(entityID) };
        }
        else
        {
          static_assert(false, "EntityID cannot be determined for non-keyed entities in a non-contiguous container.");
        }
      });

      // Check if all entities are within the tree bounds
      bool isAllEntitiesInserted = true;
      if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        auto const endIt =
          std::partition(buffer.begin(), buffer.end(), [](auto const& element) { return element.location.GetDepthID() != INVALID_DEPTH; });
        newEntityCount = std::distance(buffer.begin(), endIt);
        isAllEntitiesInserted = endIt == buffer.end();

        if (!isAllEntitiesInserted && failedEntities)
        {
          failedEntities->reserve(failedEntities->size() + static_cast<std::size_t>(std::distance(endIt, buffer.end())));
          for (auto it = endIt; it != buffer.end(); ++it)
            failedEntities->insert(it->id);
        }

        if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed)
        {
          if (!isAllEntitiesInserted)
            return false;
        }
      }

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
        detail::resize(m_reverseMap, existingEntityNum + newEntityCount);

      auto changedNodes = std::vector<std::pair<Location, std::size_t>>{};
      InsertEntityLocations<false>(
        std::span<BulkEntityLocation>(buffer.data(), newEntityCount),
        [&](Location const& location, NodeIDCR, std::size_t existingElementNum) { changedNodes.emplace_back(location, existingElementNum); });

      UpdateNodeGeometry(std::move(changedNodes), newEntities, existingEntityNum, execMode);

      return isAllEntitiesInserted;
    }


  private:
    auto AddNode(NodeIDCR nodeID)
    {
      auto [nodeIt, isNew] = m_nodes.try_emplace(nodeID);
      assert(isNew);

      InitNodeGeometry(&*nodeIt);

      auto& [parentNodeID, parentNode] = *GetParentIt(nodeID);
      auto const childID = SI::GetNonDirectChildID(parentNodeID, nodeID);

      if (!parentNode.HasChild(childID))
      {
        parentNode.LinkChild(childID, nodeID);
        // leaf node does not have MBR geometry yet
        return nodeIt;
      }

      auto const childNodeID = parentNode.GetChild(childID);
      auto const lcaNodeID = SI::GetLowestCommonAncestor(childNodeID, nodeID);
      parentNode.LinkChild(childID, lcaNodeID);

      if (nodeID == lcaNodeID)
      {
        nodeIt->second.LinkChild(SI::GetNonDirectChildID(lcaNodeID, childNodeID), childNodeID);
        return nodeIt;
      }
      else
      {
        auto [lcaIt, _] = m_nodes.emplace(lcaNodeID, Node{});
        InitNodeGeometry(&*lcaIt);

        auto& lcaNode = lcaIt->second;
        lcaNode.LinkChild(SI::GetNonDirectChildID(lcaNodeID, childNodeID), childNodeID);
        lcaNode.LinkChild(SI::GetNonDirectChildID(lcaNodeID, nodeID), nodeID);

        if constexpr (detail::is_reference_stable_v<decltype(m_nodes)>)
          return nodeIt;
        else
          return m_nodes.find(nodeID);
      }
    }

    static auto GetParentIt(auto& nodes, NodeID nodeID) noexcept
    {
      auto endIt = nodes.end();
      for (nodeID = SI::GetParentKey(nodeID); SI::IsValidKey(nodeID); nodeID = SI::GetParentKey(nodeID))
      {
        auto nodeIt = nodes.find(nodeID);
        if (nodeIt != endIt)
          return nodeIt;
      }

      return endIt;
    }

    static auto GetNodeIt(auto& nodes, auto const& searchNodeID) noexcept
    {
      auto const endIt = nodes.end();
      if (!SI::IsValidKey(searchNodeID))
        return endIt;

      auto const nodeIt = nodes.find(searchNodeID);
      if (nodeIt == endIt)
        return GetParentIt(nodes, searchNodeID);

      return nodeIt;
    }

    auto GetParentIt(NodeID nodeID) const noexcept { return GetParentIt(m_nodes, nodeID); }
    auto GetParentIt(NodeID nodeID) noexcept { return GetParentIt(m_nodes, nodeID); }
    auto GetNodeIt(auto const& searchGeometry) const noexcept { return GetNodeIt(m_nodes, m_spaceIndexing.GetNodeID(searchGeometry)); }
    auto GetNodeIt(auto const& searchGeometry) noexcept { return GetNodeIt(m_nodes, m_spaceIndexing.GetNodeID(searchGeometry)); }

    constexpr void UpdateReverseMap(EntityID entityID, NodeIDCR nodeID)
    {
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed)
        {
          auto size = detail::size(m_reverseMap);
          if (entityID >= size)
            detail::resize(m_reverseMap, std::size_t(entityID + 1));
        }

        detail::set(m_reverseMap, entityID, nodeID);
      }
    }

    NodeBox InitializeSubtreeMinimalNodeGeometry(MutableNodeValue nodeValue, EntityContainerView entities) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto nodeBox = FloatGA::MakeBoxInverted();

        // Union with all children
        for (auto const& childNodeID : GetNodeChildren(nodeValue))
        {
          auto childNodeValue = GetMutableNodeValue(childNodeID);
          auto childNodeBox = InitializeSubtreeMinimalNodeGeometry(childNodeValue, entities);
          FloatGA::UniteBoxes(nodeBox, childNodeBox);
        }

        // Union with all entities
        for (auto const& entityID : GetNodeEntities(nodeValue))
          detail::UniteInBox<FloatGA, GA>(nodeBox, EA::GetGeometry(entities, entityID));

        nodeValue->second.GetGeometry() = { FloatGA::GetBoxMinPoint(nodeBox), FloatGA::GetBoxSize(nodeBox) };
        return nodeBox;
      }
      else
      {
        return {};
      }
    }

    // Cascade update of node geometry by a new geometry
    template<bool IS_ROOT_UPDATE = false>
    void UpdateMinimalNodeGeometry(MutableNodeValue nodeValue, NodeBox const& newGeometryBox) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto& nodeGeometry = nodeValue->second.GetGeometry();
        bool const isInitialized = IsNodeGeometryInitialized(nodeGeometry);
        bool isChanged = false;
        auto& [minPoint, size] = nodeGeometry;
        if (!isInitialized)
        {
          isChanged = true;

          auto nodeBox = FloatGA::MakeBoxInverted();
          FloatGA::UniteBoxes(nodeBox, newGeometryBox);

          // it is possible that it is a new Parent node (LCA), it should update by all children
          for (auto const& childNodeID : GetNodeChildren(nodeValue))
            FloatGA::UniteBoxes(nodeBox, GetNodeBox(GetNodeValue(childNodeID)));

          minPoint = FloatGA::GetBoxMinPoint(nodeBox);
          size = FloatGA::GetBoxSize(nodeBox);
        }
        else
        {
          for (dim_t d = 0; d < GA::DIMENSION_NO; ++d)
          {
            auto minVal = FloatGA::GetPointC(minPoint, d);
            auto maxVal = minVal + FloatGA::GetPointC(size, d);

            auto const newMinVal = FloatGA::GetBoxMinC(newGeometryBox, d);
            if (newMinVal < minVal)
            {
              minVal = newMinVal;
              FloatGA::SetPointC(minPoint, d, minVal);
              isChanged = true;
            }

            auto const newMaxVal = FloatGA::GetBoxMaxC(newGeometryBox, d);
            if (newMaxVal > maxVal)
            {
              maxVal = newMaxVal;
              isChanged = true;
            }

            FloatGA::SetPointC(size, d, maxVal - minVal);
          }
        }

        if (isChanged)
        {
          auto parentNodeIt = GetParentIt(nodeValue->first);
          if (parentNodeIt != m_nodes.end())
            UpdateMinimalNodeGeometry(&*parentNodeIt, newGeometryBox);
        }
      }
      else if constexpr (IS_ROOT_UPDATE && (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None))
      {
        assert(nodeValue == GetMutableRootNodeValue());
        auto nodeBox = GetNodeBox(nodeValue);
        FloatGA::UniteBoxes(nodeBox, newGeometryBox);

        Base::SetTreeSize(FloatGA::GetBoxSize(nodeBox));
        auto const nodeMin = FloatGA::GetBoxMinPoint(nodeBox);
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
          nodeValue->second.GetGeometry() = nodeMin;
        else
          Base::SetRealTreeMinPoint(nodeMin);
      }
    }

    // Cascade initialization of node geometry
    void InitializeMinimalNodeGeometry(MutableNodeValue nodeValue, bool isCascadeMode = false, std::optional<NodeBox> entityBox = std::nullopt) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto nodeBox = FloatGA::MakeBoxInverted();
        if (entityBox)
          FloatGA::UniteBoxes(nodeBox, *entityBox);

        // Union with all children
        auto const& children = GetNodeChildren(nodeValue);
        for (auto const& childNodeID : children)
        {
          auto const childNodeValue = GetNodeValue(childNodeID);
          if (!IsNodeGeometryInitialized(childNodeValue->second.GetGeometry()))
          {
            assert(false);
            continue;
          }

          const auto childBox = GetNodeBox(childNodeValue);
          FloatGA::UniteBoxes(nodeBox, childBox);
        }

        // Initialize geometry
        nodeValue->second.GetGeometry() = { FloatGA::GetBoxMinPoint(nodeBox), FloatGA::GetBoxSize(nodeBox) };

        if (isCascadeMode)
        {
          auto parentNodeIt = GetParentIt(nodeValue->first);
          if (parentNodeIt != m_nodes.end())
          {
            UpdateMinimalNodeGeometry(&*parentNodeIt, nodeBox);
          }
        }
      }
    }

    // Cascade initialization of node geometry
    void InitializeMinimalNodeGeometry(MutableNodeValue nodeValue, EntityContainerView entities, bool isCascadeMode = false) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto nodeBox = FloatGA::MakeBoxInverted();

        // Union with all entities
        auto const& entityIDs = GetNodeEntities(nodeValue);
        for (auto const& entityID : entityIDs)
          detail::UniteInBox<FloatGA, GA>(nodeBox, EA::GetGeometry(entities, entityID));

        InitializeMinimalNodeGeometry(nodeValue, isCascadeMode, nodeBox);
      }
    }

    void InitializeRootNodeBox(EntityContainerView entities) noexcept
    {
      auto rootNodeValue = GetMutableRootNodeValue();
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        InitializeSubtreeMinimalNodeGeometry(rootNodeValue, entities);
      }
      else if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        auto nodeBox = GetNodeBox(rootNodeValue);
        if (!IsNodeGeometryInitialized(rootNodeValue->second.GetGeometry()))
          nodeBox = FloatGA::MakeBoxInverted();

        auto const& entityIDs = GetNodeEntities(rootNodeValue);
        for (auto const& entityID : entityIDs)
          detail::UniteInBox<FloatGA, GA>(nodeBox, EA::GetGeometry(entities, entityID));

        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          Base::SetRealTreeMinPoint(FloatGA::GetBoxMinPoint(nodeBox));
          Base::SetTreeSize(FloatGA::GetBoxSize(nodeBox));
        }
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
        {
          rootNodeValue->second.GetGeometry() = FloatGA::GetBoxMinPoint(nodeBox);
          Base::SetTreeSize(FloatGA::GetBoxSize(nodeBox));
        }
      }
    }

#ifdef ORTHOTREE__PUBLIC_NODE_INTERFACE
  public:
#else
  private:
#endif // ORTHOTREE__PUBLIC_NODE_INTERFACE

    constexpr NodeID Find(EntityID entityID) const noexcept
    {
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        auto const pNodeID = detail::get_if(m_reverseMap, entityID);
        if (!pNodeID)
          return GetNoneNodeID();

        return *pNodeID;
      }
      else
      {
        auto const it = std::find_if(m_nodes.begin(), m_nodes.end(), [&](auto const& keyAndValue) {
          auto const& entities = GetNodeEntities(&keyAndValue);
          return std::ranges::find(entities, entityID) != entities.end();
        });
        return it == m_nodes.end() ? GetNoneNodeID() : it->first;
      }
    }

    bool IsEveryEntityUnique() const
    {
#ifdef ORTHOTREE__DEBUG_CHECKS
      auto ids = std::vector<EntityID>();
      ids.reserve(100);
      std::for_each(m_nodes.begin(), m_nodes.end(), [&](auto& nodeValue) {
        auto const& entities = GetNodeEntities(&nodeValue);
        ids.insert(ids.end(), entities.begin(), entities.end());
      });

      auto const idsSizeBeforeUnique = ids.size();
      detail::sortAndUnique(ids);
      return idsSizeBeforeUnique == ids.size();
#else
      return true;
#endif
    }

  private:
    bool IsGeometryInTree(EA::Geometry const& entityGeometry, TFloatScalar tolerance) const noexcept
    {
      const auto treeBox = GetBox();
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
      {
        return GA::DoesBoxContainPoint(treeBox, entityGeometry, tolerance);
      }
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
      {
        return GA::AreBoxesOverlapped(treeBox, entityGeometry, true, false, tolerance);
      }
      else
      {
        static_assert(false, "Unsupported geometry type!");
      }
    }

    enum class OutOfSpaceInsertionResult
    {
      NotHandled,
      InsertedIntoRoot,
      Denied
    };
    OutOfSpaceInsertionResult HandleOutOfSpaceInsertion(EntityID entityID, EA::Geometry const& entityGeometry)
    {
      if (!IsGeometryInTree(entityGeometry, GA::BASE_TOLERANCE))
      {
        if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          auto nodeValue = GetMutableNodeValue(GetRootNodeID());
          AddNodeEntity(nodeValue, entityID);
          UpdateMinimalNodeGeometry<true>(nodeValue, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));
          return OutOfSpaceInsertionResult::InsertedIntoRoot;
        }
        else
        {
          return OutOfSpaceInsertionResult::Denied;
        }
      }

      return OutOfSpaceInsertionResult::NotHandled;
    }

  public:
    // Insert entity into the tree. If allowLeafCreation is true: The smallest node will be chosen by the max depth. If allowLeafCreation is false: The smallest existing level on the branch will be chosen.
    bool InsertIntoLeaf(EntityID entityID, EA::Geometry const& entityGeometry, InsertionMode insertionMode = InsertionMode::ExistingLeaf)
    {
      assert([insertionMode] {
        switch (insertionMode)
        {
        case InsertionMode::Balanced: return false;
        case InsertionMode::LowestLeaf:
        case InsertionMode::ExistingLeaf: return true;
        }
        return false;
      }());

      auto const oosResult = HandleOutOfSpaceInsertion(entityID, entityGeometry);
      if (oosResult != OutOfSpaceInsertionResult::NotHandled)
        return oosResult != OutOfSpaceInsertionResult::Denied;

      auto const entityNodeID = m_spaceIndexing.GetNodeID(entityGeometry);
      auto nodeIt = m_nodes.find(entityNodeID);
      if (nodeIt == m_nodes.end())
      {
        if (insertionMode == InsertionMode::LowestLeaf)
        {
          nodeIt = AddNode(entityNodeID);
        }
        else
        {
          nodeIt = GetParentIt(entityNodeID);
          if (nodeIt->second.IsAnyChildExist())
          {
            auto const childID = SI::GetNonDirectChildID(nodeIt->first, entityNodeID);
            auto const childGenerator = typename SI::ChildKeyGenerator(nodeIt->first);
            auto const childNodeID = childGenerator.GetChildNodeKey(childID);

            nodeIt = AddNode(childNodeID);
          }
        }
      }

      AddNodeEntity(&*nodeIt, entityID);
      UpdateMinimalNodeGeometry(&*nodeIt, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));

#ifdef ORTHOTREE__DEBUG_CHECKS
      assert(IsEveryEntityUnique()); // Assert means: index is already added. Wrong input!
#endif

      return true;
    }

    // Insert entity into the tree with node rebalancing
    bool Insert(EntityID entityID, EA::Geometry const& entityGeometry, EntityContainerView entities)
    {
      auto const oosResult = HandleOutOfSpaceInsertion(entityID, entityGeometry);
      if (oosResult != OutOfSpaceInsertionResult::NotHandled)
        return oosResult != OutOfSpaceInsertionResult::Denied;


      // Rules:
      // 1. If the node has a child, it is already split
      // 2. Split nodes contain stucked boxes only, In other words: new elements that would be inserted in the node (but not stucked), if the node
      // has any child node, the new element should be inserted into a child.
      // 3. Rebalance push elements downward only once.

      auto const entityNodeID = m_spaceIndexing.GetNodeID(entityGeometry);
      auto nodeIt = m_nodes.find(entityNodeID);
      auto const isNonRefinable = nodeIt != m_nodes.end();
      if (nodeIt == m_nodes.end())
        nodeIt = GetParentIt(entityNodeID);

      auto const nodeValue = &*nodeIt;
      auto const entityCount = GetNodeEntityCount(nodeValue) + 1;
      auto const isOverflowed = entityCount > Base::GetMaxElementNum();
      auto const isPreviouslyOverflowed = nodeValue->second.IsAnyChildExist();
      auto const depthID = SI::GetDepthID(nodeValue->first);

      if (isNonRefinable)
        UpdateMinimalNodeGeometry(nodeValue, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));

      // No overflow or non-refinable or max depth reached
      if ((!isPreviouslyOverflowed && !isOverflowed) || (isPreviouslyOverflowed && isNonRefinable) || depthID == Base::GetMaxDepthID())
      {
        if (!isNonRefinable)
          UpdateMinimalNodeGeometry(nodeValue, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));
        AddNodeEntity(nodeValue, entityID);
        return true;
      }

      // Previously overflowed but now non-overflowed. Just a direct child node creation is required.
      if (isPreviouslyOverflowed)
      {
        assert(!isNonRefinable);

        nodeIt = AddNode(SI::GetDirectChildNodeID(nodeValue->first, entityNodeID));
        AddNodeEntity(&*nodeIt, entityID);
        UpdateMinimalNodeGeometry(&*nodeIt, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));

        return true;
      }

      // Handling overflow

      assert(isOverflowed);

      auto const& originalEntityIDs = GetNodeEntities(nodeValue);

      auto mortonIDs = std::vector<typename SI::Location>(entityCount);
      auto entityIDs = std::vector<EntityID>{};
      entityIDs.reserve(entityCount);
      entityIDs.assign(originalEntityIDs.begin(), originalEntityIDs.end());
      entityIDs.emplace_back(entityID);

      auto locationsZip = detail::zip_view(mortonIDs, entityIDs);
      using ZipValue = decltype(locationsZip)::iterator::value_type;
      std::transform(entityIDs.begin(), entityIDs.end() - 1, locationsZip.begin(), [&](auto const& storedEntityID) -> ZipValue {
        return { m_spaceIndexing.GetLocation(EA::GetGeometry(entities, storedEntityID)), storedEntityID };
      });

      // new entity is may not added to the geometry container
      auto lastIt = locationsZip.end() - 1;
      *lastIt = { m_spaceIndexing.GetLocation(entityGeometry), entityID };

      auto beginIt = locationsZip.begin();

      // Non-refinable box entities
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
      {
        ClearNodeEntities(nodeValue->second);
      }
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
      {
        beginIt = std::partition(beginIt, locationsZip.end(), [&](auto const& element) { return element.GetFirst().GetDepthID() == depthID; });

        auto const isAllNonRefinable = beginIt == locationsZip.end();

        if (isAllNonRefinable && isNonRefinable)
        {
          AddNodeEntity(nodeValue, entityID);
          return true;
        }

        ClearNodeEntities(nodeValue->second);
        for (auto it = locationsZip.begin().GetSecond(); it != beginIt.GetSecond(); ++it)
          AddNodeEntity(nodeValue, *it);

        // Update parent node geometry once to avoid multiple updates
        UpdateMinimalNodeGeometry(nodeValue, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));
      }
      else
      {
        static_assert(false);
      }

      constexpr bool IS_ELEMENT_DEPTH_SPECIFIC = (EA::GEOMETRY_TYPE != GeometryType::Point);
      using LCAC = typename SI::template LowestCommonAncestorCalculator<IS_ELEMENT_DEPTH_SPECIFIC>;

      // Child nodes
      auto const childNodeLevelID = Base::GetMaxDepthID() - depthID - 1;
      while (beginIt != locationsZip.end())
      {
        auto const nodeChecker = typename SI::ChildCheckerFixedDepth(childNodeLevelID, beginIt.GetFirst()->GetLocationID());
        auto const nextIt =
          std::partition(beginIt, locationsZip.end(), [&](auto const& element) { return nodeChecker.Test(element.GetFirst().GetLocationID()); });

        // Create child node deeper if possible
        auto lcaHelper = LCAC(*beginIt.GetFirst());
        for (auto it = std::next(beginIt.GetFirst()); it != nextIt.GetFirst(); ++it)
          lcaHelper.Add(*it);

        auto lcaNodeID = lcaHelper.GetNodeID(Base::GetMaxDepthID());
        assert(
          lcaHelper.GetLocation(Base::GetMaxDepthID()).GetDepthID() >= depthID &&
          "Existing entities are out-of-sync with the tree. Client code may have modified the geometry of the existing entities without updating "
          "the tree.");

        auto childNodeIt = AddNode(lcaNodeID);
        auto childNodeValue = &*childNodeIt;

        bool isNewEntityContained = false;

        // Insert entities to the child node
        for (auto it = beginIt.GetSecond(); it != nextIt.GetSecond(); ++it)
        {
          // New entity will be added separately, to avoid non-containment issues in InitializeMinimalNodeGeometry
          if (entityID == *it)
          {
            isNewEntityContained = true;
            continue;
          }

          AddNodeEntity(childNodeValue, *it);
        }

        // Update child node geometry. Parent node geometry is already updated, cascading is not required.
        InitializeMinimalNodeGeometry(childNodeValue, entities, false);
        if (isNewEntityContained)
        {
          AddNodeEntity(childNodeValue, entityID);
          UpdateMinimalNodeGeometry(childNodeValue, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));
        }

        beginIt = nextIt;
      }

#ifdef ORTHOTREE__DEBUG_CHECKS
      assert(IsEveryEntityUnique()); // Assert means: index is already added. Wrong input!
#endif

      return true;
    }


    // Update id by the new bounding box information
    bool Update(EntityID entityID, EA::Geometry const& newEntityGeometry, InsertionMode insertionMode = InsertionMode::ExistingLeaf)
    {
      if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        if (!IsGeometryInTree(newEntityGeometry, GA::BASE_TOLERANCE))
          return false;
      }

      if (!EraseBase<true>(entityID))
        return false;

      bool isInserted = InsertIntoLeaf(entityID, newEntityGeometry, insertionMode);
      if (!isInserted)
        ErasePostUpdate<false>(entityID); // Finish the erase if the update is failed due to out-of-space insertion.

      return isInserted;
    }

    // Update id by the new bounding box information and the erase part is aided by the old bounding box geometry data
    bool Update(
      EntityID entityID, EA::Geometry const& oldEntityGeometry, EA::Geometry const& newEntityGeometry, InsertionMode insertionMode = InsertionMode::ExistingLeaf)
    {
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        return Update(entityID, newEntityGeometry, insertionMode);
      }
      else
      {
        if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (!IsGeometryInTree(newEntityGeometry, GA::BASE_TOLERANCE))
            return false;
        }

        if (!EraseBase<true>(entityID, oldEntityGeometry))
          return false; // entityID was not registered previously.

        bool isInserted = InsertIntoLeaf(entityID, newEntityGeometry, insertionMode);
        if (!isInserted)
          ErasePostUpdate<false>(entityID); // Finish the erase if the update is failed due to out-of-space insertion.

        return isInserted;
      }
    }

    // Update id with rebalancing by the new bounding box information
    bool Update(EntityID entityID, EA::Geometry const& newEntityGeometry, EntityContainerView entities)
    {
      if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        if (!IsGeometryInTree(newEntityGeometry, GA::BASE_TOLERANCE))
          return false;
      }

      if (!EraseBase<true>(entityID))
        return false;

      bool isInserted = Insert(entityID, newEntityGeometry, entities);
      if (!isInserted)
        ErasePostUpdate<false>(entityID); // Finish the erase if the update is failed due to out-of-space insertion.

      return isInserted;
    }

    // Update id with rebalancing by the new bounding box information and the erase part is aided by the old bounding box geometry data
    bool Update(EntityID entityID, EA::Geometry const& oldEntityGeometry, EA::Geometry const& newEntityGeometry, EntityContainerView const& entities)
    {
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        return Update(entityID, newEntityGeometry, entities);
      }
      else
      {
        if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (!IsGeometryInTree(newEntityGeometry, GA::BASE_TOLERANCE))
            return false;
        }

        if (!EraseBase<true>(entityID, oldEntityGeometry))
          return false; // entityID was not registered previously.

        auto isInserted = Insert(entityID, newEntityGeometry, entities);
        if (!isInserted)
          ErasePostUpdate<false>(entityID); // Finish the erase if the update is failed due to out-of-space insertion.

        return isInserted;
      }
    }

  public:
    struct UpdateResult
    {
      std::unordered_set<EntityID, typename EA::Hash> failedEntities;

      constexpr bool IsSuccess() const noexcept { return failedEntities.empty(); }
      constexpr explicit operator bool() const noexcept { return IsSuccess(); }
    };

  private:
    enum class BatchUpdateStatus : uint8_t
    {
      Failed,
      Stationary,
      Moved
    };

    template<typename T>
    static constexpr bool IsBatchUpdateExecModeV = std::same_as<std::remove_cvref_t<T>, SeqExec> || std::same_as<std::remove_cvref_t<T>, ParExec>;

    struct BatchUpdateAnyConvertible
    {
      template<typename T>
      operator T() const noexcept;
    };

    template<typename U>
    static constexpr auto CheckTwoFieldAggregateTypes(U const& u) noexcept
    {
      auto const& [a, b] = u;
      return std::bool_constant<std::convertible_to<decltype(a), EntityID> && std::convertible_to<decltype(b), EntityGeometry>>{};
    }

    template<typename T>
    static consteval bool IsBatchUpdatePairElementImpl() noexcept
    {
      using V = std::remove_cvref_t<T>;
      if constexpr (std::same_as<V, EntityID> || std::convertible_to<V, EntityGeometry>)
        return false;
      else if constexpr (requires(V const& v) {
                           { v.first } -> std::convertible_to<EntityID>;
                           { v.second } -> std::convertible_to<EntityGeometry>;
                         })
        return true;
      else if constexpr (requires { std::tuple_size<V>::value; })
      {
        if constexpr (std::tuple_size<V>::value == 2)
        {
          return std::convertible_to<std::tuple_element_t<0, V>, EntityID> && std::convertible_to<std::tuple_element_t<1, V>, EntityGeometry>;
        }
        else
        {
          return false;
        }
      }
      else if constexpr (
        std::is_aggregate_v<V> && !std::is_array_v<V> && !std::is_union_v<V> &&
        requires { V{ std::declval<EntityID>(), std::declval<EntityGeometry>() }; } &&
        !requires { V{ std::declval<EntityID>(), std::declval<EntityGeometry>(), BatchUpdateAnyConvertible{} }; })
      {
        return decltype(CheckTwoFieldAggregateTypes(std::declval<V const&>()))::value;
      }
      else
        return false;
    }

    template<typename T>
    static constexpr bool IsBatchUpdatePairElementV = IsBatchUpdatePairElementImpl<T>();

    template<typename TRange>
    static consteval bool IsBatchUpdateIdRangeImpl() noexcept
    {
      if constexpr (!std::ranges::input_range<TRange> || std::same_as<std::remove_cvref_t<TRange>, EntityID>)
        return false;
      else
      {
        using ValueT = std::remove_cvref_t<std::ranges::range_value_t<TRange>>;
        return std::same_as<ValueT, EntityID> || (std::convertible_to<ValueT, EntityID> && !std::convertible_to<ValueT, EntityGeometry> &&
                                                  !(EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::convertible_to<ValueT, Entity>));
      }
    }

    template<typename TRange>
    static constexpr bool IsBatchUpdateIdRangeV = IsBatchUpdateIdRangeImpl<TRange>();

    template<typename TRange>
    static consteval bool IsBatchUpdateEntityRangeImpl() noexcept
    {
      if constexpr (!std::ranges::input_range<TRange> || std::same_as<std::remove_cvref_t<TRange>, EntityID> || IsBatchUpdateIdRangeV<TRange>)
        return false;
      else
      {
        using ValueT = std::remove_cvref_t<std::ranges::range_value_t<TRange>>;
        return (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::convertible_to<ValueT, Entity>) ||
               (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && std::ranges::contiguous_range<TRange> &&
                (std::convertible_to<ValueT, EntityGeometry> || std::same_as<ValueT, Entity>)) ||
               IsBatchUpdatePairElementV<ValueT>;
      }
    }

    template<typename TRange>
    static constexpr bool IsBatchUpdateEntityRangeV = IsBatchUpdateEntityRangeImpl<TRange>();

    void RecomputeDirtyMBRs(std::vector<NodeID> const& initialDirtyNodes, auto&& getEffectiveGeometry)
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        if (initialDirtyNodes.empty())
          return;

        auto dirtyByDepth = std::vector<std::vector<NodeID>>(Base::GetDepthNo());
        auto dirtySet = std::unordered_set<NodeID, detail::SentinelMortonHash<NodeID>>{};
        dirtySet.reserve(std::min(initialDirtyNodes.size(), m_nodes.size()));

        auto const markDirty = [&](NodeIDCR nodeID) {
          if (dirtySet.insert(nodeID).second)
            dirtyByDepth[SI::GetDepthID(nodeID)].push_back(nodeID);
        };

        for (auto const& nodeID : initialDirtyNodes)
          markDirty(nodeID);

        for (depth_t depth = Base::GetDepthNo(); depth-- > 0;)
        {
          for (auto const& nodeID : dirtyByDepth[depth])
          {
            auto nodeIt = m_nodes.find(nodeID);
            if (nodeIt == m_nodes.end())
              continue;

            auto const& entities = GetNodeEntities(&*nodeIt);
            auto const& children = GetNodeChildren(&*nodeIt);
            auto& nodeGeometry = nodeIt->second.GetGeometry();
            bool const wasInitialized = IsNodeGeometryInitialized(nodeGeometry);

            if (entities.empty() && children.empty())
            {
              if (wasInitialized)
              {
                InitNodeGeometry(&*nodeIt);
                if (nodeID != GetRootNodeID())
                {
                  auto parentIt = GetParentIt(nodeID);
                  if (parentIt != m_nodes.end())
                    markDirty(parentIt->first);
                }
              }
              continue;
            }

            NodeBox newBox = FloatGA::MakeBoxInverted();
            for (auto const& entityID : entities)
              detail::UniteInBox<FloatGA, GA>(newBox, getEffectiveGeometry(entityID));

            for (auto const& childNodeID : children)
            {
              auto const childNodeValue = GetNodeValue(childNodeID);
              if (IsNodeGeometryInitialized(childNodeValue->second.GetGeometry()))
                FloatGA::UniteBoxes(newBox, GetNodeBox(childNodeValue));
            }

            bool isChanged = !wasInitialized;
            if (wasInitialized)
            {
              auto const oldBox = FloatGA::MakeBox(nodeGeometry.minPoint, FloatGA::Add(nodeGeometry.minPoint, nodeGeometry.size));
              isChanged = !FloatGA::AreBoxesEqualExact(oldBox, newBox);
            }

            if (isChanged)
            {
              nodeGeometry = { FloatGA::GetBoxMinPoint(newBox), FloatGA::GetBoxSize(newBox) };
              if (nodeID != GetRootNodeID())
              {
                auto parentIt = GetParentIt(nodeID);
                if (parentIt != m_nodes.end())
                  markDirty(parentIt->first);
              }
            }
          }
        }
      }
    }

    void RefreshRootBox(auto&& getEffectiveGeometry)
    {
      if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION && (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint))
      {
        auto rootNodeValue = GetMutableRootNodeValue();
        NodeBox rootBox = FloatGA::MakeBox();
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          auto const& minPt = Base::GetTreeBoxNominalMinPoint();
          auto const& sz = Base::GetTreeBoxNominalSize();
          rootBox = FloatGA::MakeBox(minPt, FloatGA::Add(minPt, sz));
        }
        else
        {
          auto const nodeCenter = m_spaceIndexing.CalculateNodeCenter(GetRootNodeID());
          auto const nominalMin = FloatGA::Subtract(nodeCenter, Base::GetNodeSize(1));
          auto const nominalSize = FloatGA::Multiply(m_spaceIndexing.GetSize(), TFloatScalar(CONFIG::LOOSE_FACTOR));
          rootBox = FloatGA::MakeBox(nominalMin, FloatGA::Add(nominalMin, nominalSize));
        }

        for (auto const& entityID : GetNodeEntities(rootNodeValue))
          detail::UniteInBox<FloatGA, GA>(rootBox, getEffectiveGeometry(entityID));

        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          Base::SetRealTreeMinPoint(FloatGA::GetBoxMinPoint(rootBox));
          Base::SetTreeSize(FloatGA::GetBoxSize(rootBox));
        }
        else
        {
          rootNodeValue->second.GetGeometry() = FloatGA::GetBoxMinPoint(rootBox);
          Base::SetTreeSize(FloatGA::GetBoxSize(rootBox));
        }
      }
    }

    template<typename TEntry, typename TGetEntryGeometry, typename TGetEffectiveGeometry, typename TExecMode>
    UpdateResult ExecuteBatchUpdate(
      std::vector<TEntry>& entries, TGetEntryGeometry&& getEntryGeometry, TGetEffectiveGeometry&& getEffectiveGeometry, [[maybe_unused]] TExecMode execMode)
    {
      using Location = typename SI::Location;

      auto result = UpdateResult{};
      auto const entryCount = entries.size();
      if (entryCount == 0)
        return result;

      // Classify each entry in parallel (read-only over m_nodes / m_spaceIndexing)
      auto const indices = detail::SequenceView<std::size_t>(0, entryCount);
      ORTHOTREE_EXEC_POL_DEF(epc); // GCC 11.3
      std::for_each(ORTHOTREE_EXEC_POL_ADD(epc) indices.begin(), indices.end(), [&](std::size_t idx) {
        auto& entry = entries[idx];
        if (!SI::IsValidKey(entry.oldNodeID))
        {
          entry.status = BatchUpdateStatus::Failed;
          return;
        }

        auto const oldNodeIt = m_nodes.find(entry.oldNodeID);
        if (oldNodeIt == m_nodes.end())
        {
          entry.status = BatchUpdateStatus::Failed;
          return;
        }

        entry.newLocation = m_spaceIndexing.GetLocation(getEntryGeometry(idx));
        if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (entry.newLocation.GetDepthID() == INVALID_DEPTH)
          {
            entry.status = BatchUpdateStatus::Failed;
            return;
          }
        }

        auto const newNodeID = m_spaceIndexing.GetNodeID(entry.newLocation);
        bool const isSameNode = (entry.oldNodeID == newNodeID) || (!oldNodeIt->second.IsAnyChildExist() && SI::IsParentKey(newNodeID, entry.oldNodeID));
        entry.status = isSameNode ? BatchUpdateStatus::Stationary : BatchUpdateStatus::Moved;
      });

      struct RemovedItem
      {
        NodeID oldNodeID;
        EntityID id;
      };

      bool rootTouched = false;
      auto dirtyNodes = std::vector<NodeID>{};
      auto movedBuffer = std::vector<BulkEntityLocation>{};
      auto removedItems = std::vector<RemovedItem>{};

      auto const rootNodeID = GetRootNodeID();
      for (std::size_t idx = 0; idx < entryCount; ++idx)
      {
        auto const& entry = entries[idx];
        if (entry.status == BatchUpdateStatus::Failed)
        {
          result.failedEntities.insert(entry.id);
        }
        else if (entry.status == BatchUpdateStatus::Stationary)
        {
          if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
            dirtyNodes.push_back(entry.oldNodeID);
          if (entry.oldNodeID == rootNodeID)
            rootTouched = true;
        }
        else // Moved
        {
          movedBuffer.push_back({ entry.newLocation, entry.id });
          removedItems.push_back({ entry.oldNodeID, entry.id });
        }
      }

      if (!movedBuffer.empty())
      {
        std::sort(removedItems.begin(), removedItems.end(), [](RemovedItem const& a, RemovedItem const& b) noexcept {
          if constexpr (SI::IS_LINEAR_TREE)
            return a.oldNodeID < b.oldNodeID;
          else
            return bitset_arithmetic_compare{}(a.oldNodeID, b.oldNodeID);
        });

        auto touchedSourceNodes = std::vector<NodeID>{};

        // Step 1: Compact all touched source nodes in a single pass per node (zero per-node vector allocations)
        for (std::size_t runBegin = 0; runBegin < removedItems.size();)
        {
          auto const oldNodeID = removedItems[runBegin].oldNodeID;
          std::size_t runEnd = runBegin + 1;
          while (runEnd < removedItems.size() && removedItems[runEnd].oldNodeID == oldNodeID)
            ++runEnd;

          touchedSourceNodes.push_back(oldNodeID);

          auto nodeIt = m_nodes.find(oldNodeID);
          if (nodeIt != m_nodes.end())
          {
            auto& node = nodeIt->second;
            auto& seg = node.GetEntities();
            auto const segSize = seg.size();
            auto const remCount = runEnd - runBegin;

            if (oldNodeID == rootNodeID)
              rootTouched = true;

            if (remCount >= segSize)
            {
              ClearNodeEntities(node);
            }
            else if (remCount == 1)
            {
              RemoveNodeEntity(node, removedItems[runBegin].id);
            }
            else if (remCount <= 8 || segSize <= 32)
            {
              std::size_t writeIdx = 0;
              for (std::size_t readIdx = 0; readIdx < segSize; ++readIdx)
              {
                auto const id = seg[readIdx];
                bool isRemoved = false;
                for (std::size_t r = runBegin; r < runEnd; ++r)
                {
                  if (removedItems[r].id == id)
                  {
                    isRemoved = true;
                    break;
                  }
                }
                if (!isRemoved)
                {
                  if (writeIdx != readIdx)
                    seg[writeIdx] = id;
                  ++writeIdx;
                }
              }
              if (writeIdx < segSize)
                ResizeNodeEntities(node, writeIdx);
            }
            else
            {
              auto removedSet = std::unordered_set<EntityID, typename EA::Hash>{};
              removedSet.reserve(remCount);
              for (std::size_t r = runBegin; r < runEnd; ++r)
                removedSet.insert(removedItems[r].id);

              std::size_t writeIdx = 0;
              for (std::size_t readIdx = 0; readIdx < segSize; ++readIdx)
              {
                auto const id = seg[readIdx];
                if (!removedSet.contains(id))
                {
                  if (writeIdx != readIdx)
                    seg[writeIdx] = id;
                  ++writeIdx;
                }
              }
              if (writeIdx < segSize)
                ResizeNodeEntities(node, writeIdx);
            }
          }

          runBegin = runEnd;
        }

        // Step 2: Prune newly emptied non-root nodes bottom-up and mark surviving ancestors dirty
        for (auto const& oldNodeID : touchedSourceNodes)
        {
          auto nodeIt = m_nodes.find(oldNodeID);
          if (nodeIt == m_nodes.end())
            continue;

          auto const survivorNodeID = RemoveNodeIfPossibleAndReturnSurvivor(nodeIt);
          if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
            dirtyNodes.push_back(survivorNodeID);
        }

        // Step 3: Batch re-insert moved entities using existing-tree-aware clustering pipeline
        InsertEntityLocations<true>(
          std::span<BulkEntityLocation>(movedBuffer),
          [&](Location const&, NodeIDCR touchedNodeID, std::size_t) {
            if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
              dirtyNodes.push_back(touchedNodeID);
            if (touchedNodeID == rootNodeID)
              rootTouched = true;
          },
          [&](NodeIDCR lcaNodeID) {
            if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
              dirtyNodes.push_back(lcaNodeID);
          });
      }

      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
        RecomputeDirtyMBRs(dirtyNodes, getEffectiveGeometry);

      if (rootTouched)
        RefreshRootBox(getEffectiveGeometry);

#ifdef ORTHOTREE__DEBUG_CHECKS
      assert(IsEveryEntityUnique());
#endif

      return result;
    }

  public:
    // Batch update entities from a range of updated geometries/pairs/entities.
    // Accepted updatedEntities containers:
    // - Contiguous range of EA::Geometry or EA::Entity (non-keyed; index i updates EntityID(i))
    // - Range of EA::Entity (EntityKeyed)
    // - Range of [EntityID, EA::Geometry] pairs/tuples (any EntityIdStrategy)
    // Duplicate EntityIDs in the batch follow last-write-wins semantics.
    // Returns UpdateResult containing any failed EntityIDs (convertible to bool for success check).
    template<typename TExecMode = SeqExec>
    UpdateResult Update(auto&& updatedEntities, EA::EntityContainerView existingEntities, TExecMode execMode = {})
      requires(IsBatchUpdateEntityRangeV<decltype(updatedEntities)> && IsBatchUpdateExecModeV<TExecMode>)
    {
      using RangeT = decltype(updatedEntities);
      using ValueT = std::remove_cvref_t<std::ranges::range_value_t<RangeT>>;
      using Location = typename SI::Location;

      constexpr bool IS_CONTIGUOUS_GEOMETRY_RANGE = (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed) && std::ranges::contiguous_range<RangeT> &&
                                                    (std::convertible_to<ValueT, EntityGeometry> || std::same_as<ValueT, Entity>);

      if constexpr (IS_CONTIGUOUS_GEOMETRY_RANGE)
      {
        auto const count = std::ranges::size(updatedEntities);
        if (count == 0)
          return {};

        if (m_nodes.empty())
        {
          auto result = UpdateResult{};
          result.failedEntities.reserve(count);
          for (std::size_t i = 0; i < count; ++i)
            result.failedEntities.insert(static_cast<EntityID>(i));
          return result;
        }

        constexpr bool IS_DIRECT_GEOMETRY = std::same_as<ValueT, EntityGeometry>;
        constexpr bool IS_DIRECT_ENTITY = !IS_DIRECT_GEOMETRY && std::same_as<ValueT, Entity>;
        struct ContiguousEntry
        {
          EntityID id{};
          NodeID oldNodeID{};
          Location newLocation{};
          BatchUpdateStatus status = BatchUpdateStatus::Failed;
        };

        auto entries = std::vector<ContiguousEntry>(count);
        auto convertedGeometries = std::conditional_t<IS_DIRECT_GEOMETRY || IS_DIRECT_ENTITY, std::monostate, std::vector<EntityGeometry>>{};
        if constexpr (!IS_DIRECT_GEOMETRY && !IS_DIRECT_ENTITY)
        {
          convertedGeometries.resize(count);
          auto const* dataPtr = std::ranges::data(updatedEntities);
          for (std::size_t i = 0; i < count; ++i)
            convertedGeometries[i] = static_cast<EntityGeometry>(dataPtr[i]);
        }

        auto const indices = detail::SequenceView<std::size_t>(0, count);
        ORTHOTREE_EXEC_POL_DEF(epi); // GCC 11.3
        std::for_each(ORTHOTREE_EXEC_POL_ADD(epi) indices.begin(), indices.end(), [&](std::size_t i) {
          entries[i].id = static_cast<EntityID>(i);
          if constexpr (CONFIG::USE_REVERSE_MAPPING)
          {
            auto const pNodeID = detail::get_if(m_reverseMap, entries[i].id);
            entries[i].oldNodeID = (pNodeID && *pNodeID != GetNoneNodeID()) ? *pNodeID : GetNoneNodeID();
          }
          else
          {
            entries[i].oldNodeID = GetNoneNodeID();
          }
        });

        if constexpr (!CONFIG::USE_REVERSE_MAPPING)
        {
          for (auto const& [nodeID, node] : m_nodes)
          {
            for (auto const entityID : node.GetEntities())
            {
              auto const idx = static_cast<std::size_t>(entityID);
              if (idx < count)
                entries[idx].oldNodeID = nodeID;
            }
          }
        }

        auto const getEntryGeom = [&](std::size_t idx) -> EntityGeometry const& {
          if constexpr (IS_DIRECT_GEOMETRY)
            return std::ranges::data(updatedEntities)[idx];
          else if constexpr (IS_DIRECT_ENTITY)
            return EA::GetGeometry(std::ranges::data(updatedEntities)[idx]);
          else
            return convertedGeometries[idx];
        };

        auto const getEffectiveGeom = [&](EntityID entityID) -> EntityGeometry const& {
          auto const idx = static_cast<std::size_t>(entityID);
          if (idx < count && entries[idx].status != BatchUpdateStatus::Failed)
            return getEntryGeom(idx);
          return EA::GetGeometry(existingEntities, entityID);
        };

        return ExecuteBatchUpdate(entries, getEntryGeom, getEffectiveGeom, execMode);
      }
      else
      {
        struct SparseEntry
        {
          EntityID id;
          EntityGeometry geometry;
          NodeID oldNodeID;
          Location newLocation;
          BatchUpdateStatus status;
        };

        auto entries = std::vector<SparseEntry>{};
        auto indexById = std::unordered_map<EntityID, std::size_t, typename EA::Hash>{};
        if constexpr (std::ranges::sized_range<RangeT>)
        {
          auto const sz = std::ranges::size(updatedEntities);
          if (sz == 0)
            return {};
          entries.reserve(sz);
          indexById.reserve(sz);
        }

        auto extractIdAndGeom = [](auto const& item) noexcept -> std::pair<EntityID, EntityGeometry> {
          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::same_as<ValueT, Entity>)
            return { EA::GetEntityID(item), EA::GetGeometry(item) };
          else if constexpr (requires(ValueT const& v) {
                               { v.first } -> std::convertible_to<EntityID>;
                               { v.second } -> std::convertible_to<EntityGeometry>;
                             })
            return { static_cast<EntityID>(item.first), static_cast<EntityGeometry>(item.second) };
          else if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::convertible_to<ValueT, Entity>)
          {
            Entity converted(item);
            return { EA::GetEntityID(converted), EA::GetGeometry(converted) };
          }
          else
          {
            auto const& [entityID, entityGeometry] = item;
            return { static_cast<EntityID>(entityID), static_cast<EntityGeometry>(entityGeometry) };
          }
        };

        for (auto const& item : updatedEntities)
        {
          auto [id, geom] = extractIdAndGeom(item);
          auto const [it, isInserted] = indexById.try_emplace(id, entries.size());
          if (isInserted)
            entries.push_back(SparseEntry{ id, std::move(geom), GetNoneNodeID(), Location{}, BatchUpdateStatus::Failed });
          else
            entries[it->second].geometry = std::move(geom);
        }

        if (entries.empty())
          return {};

        if (m_nodes.empty())
        {
          auto result = UpdateResult{};
          result.failedEntities.reserve(entries.size());
          for (auto const& entry : entries)
            result.failedEntities.insert(entry.id);
          return result;
        }

        if constexpr (CONFIG::USE_REVERSE_MAPPING)
        {
          ORTHOTREE_EXEC_POL_DEF(epr); // GCC 11.3
          std::for_each(ORTHOTREE_EXEC_POL_ADD(epr) entries.begin(), entries.end(), [&](SparseEntry& entry) {
            auto const pNodeID = detail::get_if(m_reverseMap, entry.id);
            entry.oldNodeID = (pNodeID && *pNodeID != GetNoneNodeID()) ? *pNodeID : GetNoneNodeID();
          });
        }
        else
        {
          for (auto const& [nodeID, node] : m_nodes)
          {
            for (auto const entityID : node.GetEntities())
            {
              if (auto const it = indexById.find(entityID); it != indexById.end())
                entries[it->second].oldNodeID = nodeID;
            }
          }
        }

        auto const getEntryGeom = [&](std::size_t idx) -> EntityGeometry const& {
          return entries[idx].geometry;
        };
        auto const getEffectiveGeom = [&](EntityID entityID) -> EntityGeometry const& {
          if (auto const it = indexById.find(entityID); it != indexById.end() && entries[it->second].status != BatchUpdateStatus::Failed)
            return entries[it->second].geometry;
          return EA::GetGeometry(existingEntities, entityID);
        };

        return ExecuteBatchUpdate(entries, getEntryGeom, getEffectiveGeom, execMode);
      }
    }

    // Batch update entities by their EntityIDs using geometries already updated in `entities`.
    // Duplicate EntityIDs in the batch are deduplicated.
    // Returns UpdateResult containing any failed EntityIDs (convertible to bool for success check).
    // Note: Because `entities` has already been mutated by the caller, if CONFIG::ALLOW_OUT_OF_SPACE_INSERTION == false
    // and CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR, any failed out-of-space entity whose sibling triggers
    // an MBR recomputation on the same node will have its current `entities` geometry read. For atomic rollback + exact MBRs
    // on out-of-space rejection, use the sparse [EntityID, Geometry] Update overload or OrthoTreeManaged::Update.
    template<typename TExecMode = SeqExec>
    UpdateResult Update(auto&& updatedEntityIDs, EA::EntityContainerView entities, TExecMode execMode = {})
      requires(IsBatchUpdateIdRangeV<decltype(updatedEntityIDs)> && IsBatchUpdateExecModeV<TExecMode>)
    {
      using RangeT = decltype(updatedEntityIDs);
      using Location = typename SI::Location;

      struct IdEntry
      {
        EntityID id{};
        NodeID oldNodeID{};
        Location newLocation{};
        BatchUpdateStatus status = BatchUpdateStatus::Failed;
      };

      auto entries = std::vector<IdEntry>{};
      auto indexById = std::unordered_map<EntityID, std::size_t, typename EA::Hash>{};
      if constexpr (std::ranges::sized_range<RangeT>)
      {
        auto const sz = std::ranges::size(updatedEntityIDs);
        if (sz == 0)
          return {};
        entries.reserve(sz);
        indexById.reserve(sz);
      }

      for (auto const& rawId : updatedEntityIDs)
      {
        auto const id = static_cast<EntityID>(rawId);
        if (indexById.try_emplace(id, entries.size()).second)
          entries.push_back(IdEntry{ id, GetNoneNodeID(), Location{}, BatchUpdateStatus::Failed });
      }

      if (entries.empty())
        return {};

      if (m_nodes.empty())
      {
        auto result = UpdateResult{};
        result.failedEntities.reserve(entries.size());
        for (auto const& entry : entries)
          result.failedEntities.insert(entry.id);
        return result;
      }

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        ORTHOTREE_EXEC_POL_DEF(epr); // GCC 11.3
        std::for_each(ORTHOTREE_EXEC_POL_ADD(epr) entries.begin(), entries.end(), [&](IdEntry& entry) {
          auto const pNodeID = detail::get_if(m_reverseMap, entry.id);
          entry.oldNodeID = (pNodeID && *pNodeID != GetNoneNodeID()) ? *pNodeID : GetNoneNodeID();
        });
      }
      else
      {
        for (auto const& [nodeID, node] : m_nodes)
        {
          for (auto const entityID : node.GetEntities())
          {
            if (auto const it = indexById.find(entityID); it != indexById.end())
              entries[it->second].oldNodeID = nodeID;
          }
        }
      }

      auto const getEntryGeom = [&](std::size_t idx) -> EntityGeometry const& {
        return EA::GetGeometry(entities, entries[idx].id);
      };
      auto const getEffectiveGeom = [&](EntityID entityID) -> EntityGeometry const& {
        return EA::GetGeometry(entities, entityID);
      };

      return ExecuteBatchUpdate(entries, getEntryGeom, getEffectiveGeom, execMode);
    }

    // Update all element which are in the given hash-table. Use with std::move
    template<typename TExecMode = SeqExec>
    void UpdateIndexes(
      std::unordered_map<EntityID, std::conditional_t<EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex, EntityID, std::optional<EntityID>>> updateMap,
      TExecMode execMode = {})
    {
      auto const updateMapEndIterator = updateMap.end();

      auto const UpdateNode = [&](Node& node) -> std::size_t {
        auto& entityIDs = node.GetEntities();
        auto entityNo = entityIDs.size();
        for (std::size_t i = 0; i < entityNo; ++i)
        {
          auto it = updateMap.find(entityIDs[i]);
          if (it == updateMapEndIterator)
            continue;

          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex)
          {
            entityIDs[i] = it->second;
          }
          else
          {
            if (it->second)
              entityIDs[i] = *it->second;
            else
            {
              --entityNo;
              entityIDs[i] = entityIDs[entityNo];
              --i;
            }
          }
          if constexpr (std::is_same_v<TExecMode, SeqExec>)
            updateMap.erase(it);
        }

        return entityNo;
      };

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        auto nodeSet = std::unordered_set<NodeID>{};
        std::vector<EntityID> oldKeysToInvalidate;
        std::vector<std::pair<EntityID, NodeID>> newMappings;
        oldKeysToInvalidate.reserve(updateMap.size());
        newMappings.reserve(updateMap.size());

        for (auto const& [oldEntityID, newEntityID] : updateMap)
        {
          auto const pNodeID = detail::get_if(m_reverseMap, oldEntityID);
          if (!pNodeID || *pNodeID == GetNoneNodeID())
            continue;

          auto const nodeID = *pNodeID;
          nodeSet.emplace(nodeID);
          oldKeysToInvalidate.push_back(oldEntityID);

          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex)
          {
            newMappings.emplace_back(newEntityID, nodeID);
          }
          else if (newEntityID)
          {
            newMappings.emplace_back(*newEntityID, nodeID);
          }
        }

        // Invalidate/erase old keys before inserting new keys so swaps/chains are order-independent.
        for (auto const oldEntityID : oldKeysToInvalidate)
        {
          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
            detail::erase(m_reverseMap, oldEntityID);
          else
            detail::set(m_reverseMap, oldEntityID, GetNoneNodeID());
        }

        for (auto const& [newEntityID, nodeID] : newMappings)
          UpdateReverseMap(newEntityID, nodeID);

        std::vector<Node*> targetNodes;
        targetNodes.reserve(nodeSet.size());
        for (auto const nodeID : nodeSet)
        {
          if (auto nodeIt = m_nodes.find(nodeID); nodeIt != m_nodes.end())
            targetNodes.push_back(&nodeIt->second);
        }

        if constexpr (std::is_same_v<TExecMode, SeqExec>)
        {
          for (Node* nodePtr : targetNodes)
          {
            auto const entityNo = UpdateNode(*nodePtr);
            if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::ContiguousIndex)
            {
              if (entityNo < nodePtr->GetEntitiesSize())
                ResizeNodeEntities(*nodePtr, entityNo);
            }
          }
        }
        else
        {
          auto newSizes = std::vector<std::size_t>(targetNodes.size());
          auto const indices = detail::SequenceView<std::size_t>(0, targetNodes.size());
          ORTHOTREE_EXEC_POL_DEF(ep);
          std::for_each(ORTHOTREE_EXEC_POL_ADD(ep) indices.begin(), indices.end(), [&](std::size_t idx) {
            newSizes[idx] = UpdateNode(*targetNodes[idx]);
          });
          if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::ContiguousIndex)
          {
            for (std::size_t idx = 0; idx < targetNodes.size(); ++idx)
            {
              if (newSizes[idx] < targetNodes[idx]->GetEntitiesSize())
                ResizeNodeEntities(*targetNodes[idx], newSizes[idx]);
            }
          }
        }
      }
      else
      {
        if constexpr (std::is_same_v<TExecMode, SeqExec>)
        {
          for (auto& [_, node] : m_nodes)
          {
            auto const entityNo = UpdateNode(node);
            if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::ContiguousIndex)
            {
              if (entityNo < node.GetEntitiesSize())
                ResizeNodeEntities(node, entityNo);
            }
          }
        }
        else
        {
          std::vector<Node*> targetNodes;
          targetNodes.reserve(m_nodes.size());
          for (auto& [_, node] : m_nodes)
            targetNodes.push_back(&node);

          auto newSizes = std::vector<std::size_t>(targetNodes.size());
          auto const indices = detail::SequenceView<std::size_t>(0, targetNodes.size());
          ORTHOTREE_EXEC_POL_DEF(ep);
          std::for_each(ORTHOTREE_EXEC_POL_ADD(ep) indices.begin(), indices.end(), [&](std::size_t idx) {
            newSizes[idx] = UpdateNode(*targetNodes[idx]);
          });
          if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::ContiguousIndex)
          {
            for (std::size_t idx = 0; idx < targetNodes.size(); ++idx)
            {
              if (newSizes[idx] < targetNodes[idx]->GetEntitiesSize())
                ResizeNodeEntities(*targetNodes[idx], newSizes[idx]);
            }
          }
        }
      }

#ifdef ORTHOTREE__DEBUG_CHECKS
      assert(IsEveryEntityUnique()); // Assert means: index replacements causes that multiple object has the same id. Wrong input!
#endif
    }

    // Reset the tree
    void Reset() noexcept
    {
      m_nodes.clear();
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        detail::clear(m_reverseMap);
      }
      m_memoryResource.Reset();
      m_spaceIndexing = {};
    }


    // Remove all elements and ids, except Root
    void Clear() noexcept
    {
      if (m_nodes.empty())
        return;

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
        detail::clear(m_reverseMap);

      m_memoryResource.Reset();
      m_memoryResource.Init();

      if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          Base::SetRealTreeMinPoint(m_spaceIndexing.GetMinPoint());
          Base::SetTreeSize(m_spaceIndexing.GetSize());
        }
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
        {
          Base::SetTreeSize(FloatGA::Multiply(m_spaceIndexing.GetSize(), TFloatScalar(CONFIG::LOOSE_FACTOR)));
        }
      }

      m_nodes.clear();
      m_nodes.emplace(CreateNode(GetRootNodeID()));
    }


    // Move the whole tree with a std::vector of the movement
    template<typename TExecMode = SeqExec>
    void Move(TVector const& moveVector, TExecMode execMode = {})
    {
      auto const moveF = detail::ConvertPoint<FloatGA, GA>(moveVector);
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        ORTHOTREE_EXEC_POL_DEF(ep); // GCC 11.3
        std::for_each(ORTHOTREE_EXEC_POL_ADD(ep) m_nodes.begin(), m_nodes.end(), [&moveF](auto& pairKeyNode) {
          if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
          {
            auto& minPoint = pairKeyNode.second.GetGeometry();
            FloatGA::MovePoint(minPoint, moveF);
          }
          else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
          {
            auto& box = pairKeyNode.second.GetGeometry();
            FloatGA::MovePoint(box.minPoint, moveF);
          }
        });
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE != NodeGeometryStorage::None)
      {
        static_assert(false, "Unsupported NODE_GEOMETRY_STORAGE value!");
      }

      Base::MoveTreeBox(moveF);
      m_spaceIndexing.Move(moveVector);
    }

  private:
    NodeID RemoveNodeIfPossibleAndReturnSurvivor(auto nodeIt)
    {
      while (true)
      {
        auto& [nodeID, node] = *nodeIt;
        if (nodeID == GetRootNodeID())
          return nodeID;

        if (node.IsAnyChildExist() || !IsNodeEntitiesEmpty(&*nodeIt))
          return nodeID;

        m_memoryResource.Deallocate(node.GetEntitySegment());
        auto parentNodeIt = GetParentIt(nodeID);

        auto& [parentNodeID, parentNode] = *parentNodeIt;
        parentNode.UnlinkChild(SI::GetNonDirectChildID(parentNodeID, nodeID));
        m_nodes.erase(nodeIt);

        nodeIt = parentNodeIt;
      }
    }

    void RemoveNodeIfPossible(auto nodeIt) { RemoveNodeIfPossibleAndReturnSurvivor(nodeIt); }

    void DecreaseEntityIDs([[maybe_unused]] EntityID entityID) noexcept
    {
      if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex)
      {
        for (auto& [_, node] : m_nodes)
          node.DecreaseEntityIDs(entityID);

        if constexpr (CONFIG::USE_REVERSE_MAPPING && EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex)
          detail::decrementKeys(m_reverseMap, entityID);
      }
    }

    template<bool IS_PART_OF_UPDATE = false>
    constexpr void ErasePostUpdate(EntityID entityID)
    {
      if constexpr (IS_PART_OF_UPDATE)
      {
        if constexpr (CONFIG::USE_REVERSE_MAPPING)
        {
          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
            detail::erase(m_reverseMap, entityID);
          else if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::StableIndex)
            detail::set(m_reverseMap, entityID, GetNoneNodeID());
        }
      }
      else
      {
        if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex)
          DecreaseEntityIDs(entityID);
        else if constexpr (CONFIG::USE_REVERSE_MAPPING && EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
          detail::erase(m_reverseMap, entityID);
        else if constexpr (CONFIG::USE_REVERSE_MAPPING && EA::ENTITY_ID_STRATEGY == EntityIdStrategy::StableIndex)
          detail::set(m_reverseMap, entityID, GetNoneNodeID());
      }
    }

    template<bool IS_PART_OF_UPDATE = false>
    constexpr bool EraseBase(EntityID entityID)
    {
      bool isErased = false;

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        auto pNodeID = detail::get_if(m_reverseMap, entityID);
        if (!pNodeID || *pNodeID == GetNoneNodeID())
          return false;

        auto nodeIt = m_nodes.find(*pNodeID);
        if (nodeIt == m_nodes.end() || !RemoveNodeEntity(nodeIt->second, entityID))
          return false;

        RemoveNodeIfPossible(nodeIt);
        isErased = true;
      }
      else
      {
        for (auto nodeIt = m_nodes.begin(); nodeIt != m_nodes.end(); ++nodeIt)
        {
          if (!RemoveNodeEntity(nodeIt->second, entityID))
            continue;

          isErased = true;
          RemoveNodeIfPossible(nodeIt);
          break;
        }
      }

      if (!isErased)
        return false;

      ErasePostUpdate<IS_PART_OF_UPDATE>(entityID);
      return true;
    }

    template<bool IS_PART_OF_UPDATE = false>
    constexpr bool EraseBase(EntityID entityID, EA::Geometry const& entityGeometry)
    {
      auto nodeIt = GetNodeIt(entityGeometry);
      if (nodeIt == m_nodes.end())
        return false; // entity's geometry is not in the handled space

      // entityID may be in a parent node, so we need to check all the way up to the root
      while (!RemoveNodeEntity(nodeIt->second, entityID))
      {
        nodeIt = GetParentIt(nodeIt->first);
        if (nodeIt == m_nodes.end())
          return false; // entity is not in the tree
      }

      RemoveNodeIfPossible(nodeIt);
      ErasePostUpdate<IS_PART_OF_UPDATE>(entityID);
      return true;
    }

  public: // Entity handling
    // Erase entity via reverse mapping or brute force search. Reverse mapping is recommended.
    constexpr bool Erase(EntityID entityID) { return EraseBase(entityID); }

    // Erase id, aided with the original geometry. Reverse mapping is not used in this function, consider its usage, with the alternative Erase().
    constexpr bool Erase(EntityID entityID, EA::Geometry const& entityGeometry) { return EraseBase(entityID, entityGeometry); }

  public: // Search functions
    bool Contains(EA::Geometry const& geometry, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE) const noexcept
    {
      for (auto nodeIt = GetNodeIt(geometry); nodeIt != m_nodes.end(); nodeIt = GetParentIt(nodeIt->first))
      {
        auto const& nodeEntityIDs = GetNodeEntities(&*nodeIt);
        bool const found = std::any_of(nodeEntityIDs.begin(), nodeEntityIDs.end(), [&](auto const& entityID) {
          if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
          {
            return GA::ArePointsEqual(geometry, EA::GetGeometry(entities, entityID), tolerance);
          }
          else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
          {
            return GA::AreBoxesEqual(geometry, EA::GetGeometry(entities, entityID), tolerance);
          }
          else
          {
            static_assert(false, "Unsupported geometry type!");
          }
          ORTHOTREE_UNREACHABLE();
        });
        if (found)
          return true;
      }

      return false;
    }

    bool Contains(EntityID const& entityID, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE) const noexcept
    {
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        auto const pNodeID = detail::get_if(m_reverseMap, entityID);
        return pNodeID != nullptr && *pNodeID != GetNoneNodeID();
      }
      else
      {
        if (entities.size() == 0)
          return false;

        auto const& entityGeometry = EA::GetGeometry(entities, entityID);
        return Contains(entityGeometry, entities, tolerance);
      }
    }
  };
} // namespace OrthoTree


namespace OrthoTree
{
  // Non-owning ortho-tree with compact SoA storage for not changing datasets.
  template<typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  class StaticLinearOrthoTreeCore : public OrthoTreeCoreBase<TEntityAdapter, TGeometryAdapter, TConfiguration>
  {
  public:
    using Base = OrthoTreeCoreBase<TEntityAdapter, TGeometryAdapter, TConfiguration>;
    ORTHOTREE_DEPENDENT_TYPES(Base);

  public:
    using SI = typename Base::SI;

    using NodeID = uint32_t;
    using NodeIDCR = NodeID;

    using NodeValue = NodeID;

  private:
    static_assert(GA::DIMENSION_NO <= 16);
    static_assert(SI::IS_LINEAR_TREE);

  private:
    using MGSI = typename detail::MortonGridSpaceIndexing<GA, CONFIG::ALLOW_OUT_OF_SPACE_INSERTION, CONFIG::LOOSE_FACTOR, CONFIG::MAX_ALLOWED_DEPTH_ID>;

    using Segment256 = detail::NodeStorage256::EntitySegment;
    using Segment65536 = detail::NodeStorage65536::EntitySegment;
    using SegmentGeneral = detail::NodeStorageGeneral::EntitySegment;

    using NodeStorage256 = detail::NodeStorage256;
    using NodeStorage65536 = detail::NodeStorage65536;
    using NodeStorageGeneral = detail::NodeStorageGeneral;

    using NodeGeometry =
      std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None, std::monostate, std::vector<typename Base::NodeGeometry>>;

  private: // Data
    std::variant<NodeStorage256, NodeStorage65536, NodeStorageGeneral> m_nodes;
    std::vector<uint8_t> m_nodeDepthIDs;
    std::vector<EntityID> m_entityStorage;
    NodeGeometry m_nodeGeometry;

  private: // Serialization
    static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

    template<typename TArchive, typename TEntityAdapter_, typename TGeometryAdapter_, typename TConfiguration_>
    friend void serialize(TArchive& ar, StaticLinearOrthoTreeCore<TEntityAdapter_, TGeometryAdapter_, TConfiguration_>& core);

  public: // Constructors
    // Default constructor. Requires Create call before usage.
    constexpr StaticLinearOrthoTreeCore() = default;

    constexpr StaticLinearOrthoTreeCore(StaticLinearOrthoTreeCore const&) = default;
    constexpr StaticLinearOrthoTreeCore& operator=(StaticLinearOrthoTreeCore const&) = default;
    constexpr StaticLinearOrthoTreeCore(StaticLinearOrthoTreeCore&&) noexcept = default;
    constexpr StaticLinearOrthoTreeCore& operator=(StaticLinearOrthoTreeCore&&) noexcept = default;

    // Initialize the base octree structure with entity collection
    template<typename TExecMode = SeqExec>
    explicit StaticLinearOrthoTreeCore(
      EA::EntityContainerView entities,
      std::optional<depth_t> maxDepthIDIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
    {
      [[maybe_unused]] auto isSuccessfullyInsertedAllElements =
        Create(entities, maxDepthIDIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
      assert(isSuccessfullyInsertedAllElements);
    }

    // Initialize the base octree structure with entity collection and parallel tree-building option
    template<typename TExecMode>
    StaticLinearOrthoTreeCore(
      TExecMode execMode,
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIDIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
    {
      [[maybe_unused]] auto isSuccessfullyInsertedAllElements =
        Create(entities, maxDepthIDIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
      assert(isSuccessfullyInsertedAllElements);
    }

  public:
    constexpr TBox GetBox() const noexcept
    {
      if (GetNodeCount() == 0)
        return GA::MakeBox();

      auto box = GA::MakeBox();
      auto const& minPoint = [&]() -> decltype(auto) {
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
          return Base::GetTreeBoxNominalMinPoint();
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
          return m_nodeGeometry[GetRootNodeID()];
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
            return Base::GetTreeBoxRealMinPoint();
          else
            return Base::GetTreeBoxNominalMinPoint();
        }
      }();

      auto const& size = [&]() -> decltype(auto) {
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
          return Base::GetTreeBoxNominalSize();
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
          return Base::GetNodeSize(0);
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
            return Base::GetTreeBoxRealSize();
          else
            return Base::GetTreeBoxNominalSize();
        }
      }();

      detail::static_for<GA::DIMENSION_NO>([&](auto dimensionID) {
        auto const minC = FloatGA::GetPointC(minPoint, dimensionID);
        GA::SetBoxMinC(box, dimensionID, static_cast<TScalar>(minC));
        GA::SetBoxMaxC(box, dimensionID, static_cast<TScalar>(minC + FloatGA::GetPointC(size, dimensionID)));
      });

      return box;
    }


    // Node API
#ifdef ORTHOTREE__PUBLIC_NODE_INTERFACE
  public:
#else
  protected:
#endif
    static NodeID GetRootNodeID() noexcept { return 0; }

    constexpr NodeID GetRootNodeValue() const noexcept { return GetRootNodeID(); }

    constexpr NodeID GetNodeValue(NodeID nodeID) const noexcept { return nodeID; }

    constexpr std::size_t GetNodeCount() const noexcept { return m_nodeDepthIDs.size(); }

    constexpr std::size_t GetNodeEntityCount(NodeValue nodeID) const noexcept
    {
      return std::visit([&](auto const& nodes) { return nodes.nodeEntitySegment[nodeID].length; }, m_nodes);
    }

    constexpr detail::SequenceView<NodeID> GetNodeChildren(NodeValue nodeID) const noexcept
    {
      return std::visit(
        [nodeID](auto const& nodes) {
          if (nodes.nodeChildSegmentBegins.size() <= 1 || nodeID >= nodes.nodeChildSegmentBegins.size() - 1)
            return detail::SequenceView<NodeID>(static_cast<NodeID>(0), static_cast<NodeID>(0));

          return detail::SequenceView<NodeID>(
            static_cast<NodeID>(nodes.nodeChildSegmentBegins[nodeID]), static_cast<NodeID>(nodes.nodeChildSegmentBegins[nodeID + 1]));
        },
        m_nodes);
    }

    constexpr std::span<EntityID const> GetNodeEntities(NodeValue nodeID) const noexcept
    {
      return std::visit(
        [this, nodeID](auto const& nodes) {
          auto const [beginID, length] = nodes.nodeEntitySegment[nodeID];
          return std::span<EntityID const>(&m_entityStorage[beginID], length);
        },
        m_nodes);
    }

    constexpr bool IsNodeEntitiesEmpty(NodeValue nodeID) const noexcept
    {
      return std::visit([nodeID](auto const& nodes) { return nodes.nodeEntitySegment[nodeID].length == 0; }, m_nodes);
    }

    constexpr decltype(auto) GetNodeMinPoint(NodeValue nodeID) const noexcept
    {
      static_assert(CONFIG::NODE_GEOMETRY_STORAGE != NodeGeometryStorage::None, "Real-time min-point calculation is not supported!");

      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        return m_nodeGeometry[nodeID];
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        return m_nodeGeometry[nodeID].minPoint;
      }
      else
      {
        static_assert(false, "Unsupported node geometry storage!");
      }
    }

    constexpr decltype(auto) GetNodeSize(NodeValue nodeID) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        return Base::GetNodeSize(m_nodeDepthIDs[nodeID]);
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        return m_nodeGeometry[nodeID].size;
      }
      else
      {
        static_assert(false, "Unsupported node geometry storage!");
      }
    }

    constexpr NodeBox GetNodeBox(NodeValue nodeID) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        return Base::GetNodeBox(m_nodeDepthIDs[nodeID], m_nodeGeometry[nodeID]);
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto const& [minPoint, size] = m_nodeGeometry[nodeID];
        return FloatGA::MakeBox(minPoint, FloatGA::Add(minPoint, size));
      }
      else
      {
        static_assert(false, "Unsupported node geometry storage!");
      }
    }

  private: // Build
    constexpr void InitBase(NodeVector const& boxSpaceMinPoint, NodeVector const& boxSpaceSize, depth_t maxDepthID, std::size_t maxElementNo) noexcept
    {
      Base::InitBase(boxSpaceMinPoint, boxSpaceSize, maxDepthID, maxElementNo);

      ORTHOTREE_CRASH_IF(
        GetNodeCount() > 0, "To build/setup/create the tree, use the Create() [recommended] or Init() function. If an already built tree is wanted to be reset, use the Reset() function before Init().");
    }

  private:
    template<typename TExecMode = SeqExec>
    void InitializeMinimalNodeGeometry(EntityContainerView entities, TExecMode execMode = {})
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto const nodeCount = static_cast<uint32_t>(m_nodeDepthIDs.size());
        if (nodeCount == 0)
          return;

        // Group nodes by depth for safe parallel/iterative bottom-up processing
        std::vector<std::vector<uint32_t>> nodesAtDepth(Base::GetMaxDepthID() + 1);
        for (uint32_t i = 0; i < nodeCount; ++i)
          nodesAtDepth[m_nodeDepthIDs[i]].push_back(i);

        auto const processNode = [&](uint32_t nodeID) {
          auto nodeBox = FloatGA::MakeBoxInverted();

          std::visit(
            [&](auto const& nodes) {
              auto const [beginID, length] = nodes.nodeEntitySegment[nodeID];
              for (storage_index_t j = beginID, endID = static_cast<storage_index_t>(beginID) + length; j < endID; ++j)
                detail::UniteInBox<FloatGA, GA>(nodeBox, EA::GetGeometry(entities, m_entityStorage[j]));

              if (nodes.nodeChildSegmentBegins.size() <= static_cast<std::size_t>(nodeID) + 1)
                return;

              auto const childBeginNodeID = nodes.nodeChildSegmentBegins[nodeID];
              auto const childEndNodeID = nodes.nodeChildSegmentBegins[nodeID + 1];
              for (auto childID = childBeginNodeID; childID < childEndNodeID; ++childID)
                FloatGA::UniteBoxes(nodeBox, GetNodeBox(childID));
            },
            m_nodes);

          m_nodeGeometry[nodeID] = { FloatGA::GetBoxMinPoint(nodeBox), FloatGA::GetBoxSize(nodeBox) };
        };

        // Process depths bottom-up
        for (int d = static_cast<int>(Base::GetMaxDepthID()); d >= 0; --d)
        {
          auto const& currentLevelNodes = nodesAtDepth[d];
          if (currentLevelNodes.empty())
            continue;

          ORTHOTREE_EXEC_POL_DEF(ep);
          std::for_each(ORTHOTREE_EXEC_POL_ADD(ep) currentLevelNodes.begin(), currentLevelNodes.end(), processNode);
        }
      }
    }

  private:
    constexpr std::size_t GetMaxPossibleNodeCount(std::size_t entityCount) const noexcept
    {
      if (entityCount == 0)
        return 0;

      // Assuming perfect tree
      // - All entities are in a leaf node as a single entity

      auto const calculateNodeNum = [](depth_t depthID) noexcept -> std::size_t {
        auto const totalBits = static_cast<std::size_t>(GA::DIMENSION_NO) * (static_cast<std::size_t>(depthID) + 1);
        if (totalBits >= sizeof(std::size_t) * CHAR_BIT)
          return std::numeric_limits<std::size_t>::max();

        return (detail::pow2(totalBits) - 1) / (SI::CHILD_NO - 1);
      };

      auto const maxNodeNumByMaxDepth = calculateNodeNum(Base::GetMaxDepthID());
      auto const possiblyFullLevels = std::min(Base::GetMaxDepthID(), static_cast<depth_t>(std::bit_width(entityCount - 1) / GA::DIMENSION_NO));
      auto const fullNodes = calculateNodeNum(possiblyFullLevels);
      auto const tailLevels = Base::GetMaxDepthID() - possiblyFullLevels;

      std::size_t maxNodeNumByEntities = std::numeric_limits<std::size_t>::max();
      if (fullNodes != std::numeric_limits<std::size_t>::max())
      {
        if (tailLevels == 0 || entityCount <= (std::numeric_limits<std::size_t>::max() - fullNodes) / tailLevels)
          maxNodeNumByEntities = fullNodes + tailLevels * entityCount;
      }

      return std::min(maxNodeNumByEntities, maxNodeNumByMaxDepth);
    }

    constexpr void InitNodeGeometry(NodeID nodeID, SI::Location location, MGSI const& spaceIndexing) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        return;
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        auto const mortonNodeID = spaceIndexing.GetNodeID(location);
        auto const nodeCenter = spaceIndexing.CalculateNodeCenter(mortonNodeID);
        auto const& nodeHalfSize = Base::GetNodeSize(location.GetDepthID() + 1);

        m_nodeGeometry[nodeID] = FloatGA::Subtract(nodeCenter, nodeHalfSize);
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        return;
      }
      else
      {
        static_assert(false, "Unsupported node geometry storage!");
      }
    }

    template<typename TNodeStorage>
    static constexpr bool IsFit(std::size_t entityCount, std::size_t maxNodeCount) noexcept
    {
      return maxNodeCount < std::numeric_limits<typename TNodeStorage::NodeSegmentIndex>::max() &&
             entityCount < std::numeric_limits<typename TNodeStorage::EntitySegment::Begin>::max() &&
             entityCount < std::numeric_limits<typename TNodeStorage::EntitySegment::Length>::max();
    }

#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ >= 11
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
#pragma GCC diagnostic ignored "-Warray-bounds"
#endif
    constexpr NodeID CreateNode(
      SI::Location location, storage_index_t nodeEntityBeginID, storage_index_t nodeEntityCount, uint32_t childNodeCount, MGSI const& spaceIndexing)
    {
      auto const nodeID = static_cast<NodeID>(m_nodeDepthIDs.size());

      m_nodeDepthIDs.push_back(static_cast<uint8_t>(location.GetDepthID()));
      std::visit(
        [&](auto& nodes) {
          using NodeStorage = std::decay_t<decltype(nodes)>;
          using EntitySegment = typename NodeStorage::EntitySegment;
          using NodeSegmentIndex = typename NodeStorage::NodeSegmentIndex;

          nodes.nodeEntitySegment.push_back(
            EntitySegment{ static_cast<typename EntitySegment::Begin>(nodeEntityBeginID), static_cast<typename EntitySegment::Length>(nodeEntityCount) });

          // Child node segment is filled if there are child nodes. Leaf nodes' segments are not created to save space, and GetNodeChildren() returns empty view for them.
          if (childNodeCount > 0)
          {
            nodes.nodeChildSegmentBegins.resize(nodeID + 2, nodes.nodeChildSegmentBegins.back());
            nodes.nodeChildSegmentBegins.back() += static_cast<NodeSegmentIndex>(childNodeCount);
          }
        },
        m_nodes);

      if constexpr (!std::is_same_v<decltype(m_nodeGeometry), std::monostate>)
      {
        m_nodeGeometry.push_back({});
      }
      InitNodeGeometry(nodeID, location, spaceIndexing);
      return nodeID;
    }
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ >= 11
#pragma GCC diagnostic pop
#endif

    // Build the tree in depth-first order
    template<bool ARE_LOCATIONS_SORTED>
    constexpr void Build(auto const& rootBeginLocationIt, auto const& rootEndLocationIt, MGSI const& spaceIndexing)
    {
      // Breadth-first build is required to ensure continuous addition of child nodes in nodeChildIDs

      struct NodeProcessingData
      {
        typename SI::Location location = {};
        storage_index_t beginID = 0, length = 0;
      };

      using LCAC = typename SI::template LowestCommonAncestorCalculator<EA::GEOMETRY_TYPE != OrthoTree::GeometryType::Point>;

      auto nodeQueue = std::queue<NodeProcessingData>();
      nodeQueue.push(NodeProcessingData{ {}, 0, detail::size<storage_index_t>(rootBeginLocationIt, rootEndLocationIt) });

      while (!nodeQueue.empty())
      {
        auto [location, nodeEntityBeginID, nodeEntityCount] = nodeQueue.front();
        nodeQueue.pop();

        auto depthID = location.GetDepthID();

        if (nodeEntityCount <= Base::GetMaxElementNum() || depthID >= Base::GetMaxDepthID())
        {
          CreateNode(location, nodeEntityBeginID, nodeEntityCount, 0, spaceIndexing);
          continue;
        }

        auto beginIt = rootBeginLocationIt + nodeEntityBeginID;
        auto endIt = beginIt + nodeEntityCount;
        auto const endID = nodeEntityBeginID + nodeEntityCount;

        storage_index_t nonRefinableEntityCount = 0;
        if constexpr (EA::GEOMETRY_TYPE == OrthoTree::GeometryType::Box)
        {
          auto nonRefinableEndIt = beginIt;
          if constexpr (ARE_LOCATIONS_SORTED)
          {
            nonRefinableEndIt =
              std::partition_point(beginIt, endIt, [depthID](auto const& location) { return location.GetFirst().GetDepthID() == depthID; });
          }
          else
          {
            nonRefinableEndIt = std::partition(beginIt, endIt, [depthID](auto const& location) { return location.GetFirst().GetDepthID() == depthID; });
          }

          if (beginIt != nonRefinableEndIt)
          {
            nonRefinableEntityCount = detail::size<storage_index_t>(beginIt, nonRefinableEndIt);
            if (nonRefinableEntityCount == nodeEntityCount)
            {
              CreateNode(location, nodeEntityBeginID, nodeEntityCount, 0, spaceIndexing);
              continue;
            }

            beginIt = nonRefinableEndIt;
          }
        }
        auto beginID = nodeEntityBeginID + nonRefinableEntityCount;

        ++depthID;
        auto const examinedLevelID = Base::GetExaminationLevelID(depthID);

        uint32_t childNodeCount = 0;
        while (beginID < endID)
        {
          auto const& pivot = (*beginIt).GetFirst();
          auto const childChecker = typename SI::ChildCheckerFixedDepth(examinedLevelID, pivot.GetLocationID());

          auto lcah = LCAC(pivot);
          auto childEndIt = [&] {
            if constexpr (ARE_LOCATIONS_SORTED)
            {
              auto childEndIt =
                std::partition_point(beginIt, endIt, [&](auto const& location) { return childChecker.Test(location.GetFirst().GetLocationID()); });
              for (auto it = beginIt; it != childEndIt; ++it)
                lcah.Add((*it).GetFirst());

              return childEndIt;
            }
            else
            {
              return Partitioning::partition(
                beginIt,
                endIt,
                [&](auto const& location) { return childChecker.Test(location.GetFirst().GetLocationID()); },
                [&](auto const& loc) { lcah.Add(loc.GetFirst()); });
            }
          }();

          auto childEntityCount = detail::size<storage_index_t>(beginIt, childEndIt);
          nodeQueue.push(NodeProcessingData{ lcah.GetLocation(Base::GetMaxDepthID()), beginID, childEntityCount });

          ++childNodeCount;
          beginID += childEntityCount;
          beginIt = childEndIt;
        }

        CreateNode(location, nodeEntityBeginID, nonRefinableEntityCount, childNodeCount, spaceIndexing);
      }
    }

  public: // Create
    // Create
    template<typename TExecMode = SeqExec, bool ARE_ENTITIES_SURELY_IN_MODELSPACE = false>
    bool Create(
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNumInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
    {
      auto const entityCount = entities.size();
      auto const boxSpace = boxSpaceOptional ? detail::ConvertBox<FloatGA, GA>(*boxSpaceOptional)
                                             : (entityCount > 0 ? Base::ComputeBoundingBox(entities) : FloatGA::MakeBox());
      constexpr depth_t MAX_DEPTH_LIMIT = std::min(CONFIG::MAX_ALLOWED_DEPTH_ID, SI::MAX_THEORETICAL_DEPTH_ID);
      auto const maxDepthID = (!maxDepthIn || maxDepthIn == depth_t{})
                              ? detail::EstimateMaxDepth<GA::DIMENSION_NO, MAX_DEPTH_LIMIT>(entityCount, maxElementNumInNode)
                              : *maxDepthIn;
      auto const spaceIndexing = MGSI(maxDepthID, boxSpace);
      InitBase(spaceIndexing.GetMinPoint(), spaceIndexing.GetSize(), maxDepthID, maxElementNumInNode);

      if (entityCount == 0)
        return true;


      auto mortonIDs = std::vector<typename SI::Location>(entityCount);
      m_entityStorage.resize(entityCount);

      auto locationsZip = detail::zip_view(mortonIDs, m_entityStorage);
      using Location = decltype(locationsZip)::iterator::value_type;

      ORTHOTREE_EXEC_POL_DEF(epf); // GCC 11.3
      std::transform(ORTHOTREE_EXEC_POL_ADD(epf) entities.begin(), entities.end(), locationsZip.begin(), [&](auto const& entity) -> Location {
        return { spaceIndexing.GetLocation(EA::GetGeometry(entity)), EA::GetEntityID(entities, entity) };
      });

      bool outOfSpace = false;
      auto endIt = locationsZip.end();
      if constexpr (!ARE_ENTITIES_SURELY_IN_MODELSPACE && !CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        endIt = std::partition(locationsZip.begin(), endIt, [](auto const& element) { return element.GetFirst().GetDepthID() != INVALID_DEPTH; });
        outOfSpace = endIt != locationsZip.end();
        if (outOfSpace)
          m_entityStorage.resize(detail::size(locationsZip.begin(), endIt));
      }

      constexpr bool ARE_LOCATIONS_SORTED = std::is_same_v<TExecMode, ExecutionTags::Parallel>;
      if constexpr (ARE_LOCATIONS_SORTED)
      {
        ORTHOTREE_EXEC_POL_DEF(eps); // GCC 11.3
        std::sort(ORTHOTREE_EXEC_POL_ADD(eps) locationsZip.begin(), endIt, [](auto const& l, auto const& r) {
          using std::get;
          return get<0>(l) < get<0>(r);
        });
      }

      auto const maxNodeCount = GetMaxPossibleNodeCount(entityCount);
      if (IsFit<NodeStorage256>(entityCount, maxNodeCount))
        m_nodes = NodeStorage256{ .nodeChildSegmentBegins = { 1 }, .nodeEntitySegment = {} };
      else if (IsFit<NodeStorage65536>(entityCount, maxNodeCount))
        m_nodes = NodeStorage65536{ .nodeChildSegmentBegins = { 1 }, .nodeEntitySegment = {} };
      else
        m_nodes = NodeStorageGeneral{ .nodeChildSegmentBegins = { 1 }, .nodeEntitySegment = {} };

      auto const estimatedNodeNum = detail::EstimateNodeNumber<GA::DIMENSION_NO, MAX_DEPTH_LIMIT>(entityCount, maxDepthID, maxElementNumInNode);

      std::visit(
        [&](auto& nodes) {
          nodes.nodeChildSegmentBegins.reserve(estimatedNodeNum);
          nodes.nodeEntitySegment.reserve(estimatedNodeNum);
        },
        m_nodes);

      m_nodeDepthIDs.reserve(estimatedNodeNum);
      if constexpr (!std::is_same_v<decltype(m_nodeGeometry), std::monostate>)
        m_nodeGeometry.reserve(estimatedNodeNum);

      Build<ARE_LOCATIONS_SORTED>(locationsZip.begin(), endIt, spaceIndexing);
      InitializeMinimalNodeGeometry(entities, execMode);
      return !outOfSpace;
    }

  public: // Create
    // Create
    template<typename TExecMode = SeqExec>
    static bool Create(
      StaticLinearOrthoTreeCore& tree,
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
    {
      return tree.Create<TExecMode>(entities, maxDepthIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
    }

#ifdef ORTHOTREE__PUBLIC_LINEARDATA_INTERFACE
  public:
#else
  protected:
#endif
    auto const& GetNodes() const noexcept { return m_nodes; }
    auto const& GetNodeGeometries() const noexcept { return m_nodeGeometry; }
    auto const& GetNodeDepthIDs() const noexcept { return m_nodeDepthIDs; }
    auto const& GetEntityStorage() const noexcept { return m_entityStorage; }
  };
} // namespace OrthoTree


namespace OrthoTree
{

  // TraverseControl is the result type of node-visitor functions' procedure.
  enum class TraverseControl
  {
    Terminate,    // Terminates the traverse
    SkipChildren, // Skips children nodes
    Continue      // Continues the traverse
  };

  // OrthoTree: Non-owning Base container which spatially organize data ids in N dimension space into a hash-table by Morton Z order.
  template<typename T>
  concept OrthoTreeCoreView = requires(
    const T ct,
    typename T::NodeIDCR nodeID,
    typename T::NodeValue nodeValue,
    typename T::EA::Geometry const& geometry,
    typename T::EA::EntityContainerView entities,
    typename T::EntityID entityID) {
    typename T::NodeID;
    typename T::NodeIDCR;
    typename T::NodeValue;
    typename T::EA;
    typename T::GA;
    typename T::CONFIG;
    typename T::FloatGA;

    { T::GetRootNodeID() } -> std::convertible_to<typename T::NodeID>;
    { ct.GetRootNodeValue() } -> std::convertible_to<typename T::NodeValue>;
    { ct.GetNodeValue(nodeID) } -> std::convertible_to<typename T::NodeValue>;

    { ct.GetNodeChildren(nodeValue) };
    { ct.GetNodeEntities(nodeValue) };

    { ct.GetNodeBox(nodeValue) };
    { ct.GetNodeMinPoint(nodeValue) };
    { ct.GetNodeSize(nodeValue) };
    { ct.AreChildNodesOverlapping() } -> std::convertible_to<bool>;

    { ct.IsNodeEntitiesEmpty(nodeValue) } -> std::convertible_to<bool>;

    { ct.GetNodeCount() } -> std::convertible_to<std::size_t>;
  };

  template<typename TOrthoTreeCore>
  class OrthoTreeQueryBase : public TOrthoTreeCore
  {
  public:
    using Core = TOrthoTreeCore;
    ORTHOTREE_DEPENDENT_TYPES(Core);

  public:
#ifdef ORTHOTREE__PUBLIC_NODE_INTERFACE
    static_assert(OrthoTreeCoreView<TOrthoTreeCore>);
#endif
    static_assert(GeometryAdapterConcept<GA, GA::DIMENSION_NO, TVector, TBox, TRay, TPlane, TScalar, TFloatScalar>);
    static_assert(0 < GA::DIMENSION_NO && GA::DIMENSION_NO < 64);

    static_assert(std::is_trivially_copyable_v<EntityID>, "Only trivially copyable EntityID types are supported!");
    static_assert(CONFIG::IS_HOMOGENEOUS_GEOMETRY, "Mixed geometry types are not supported yet!");
    static_assert(EA::GEOMETRY_TYPE == GeometryType::Point || EA::GEOMETRY_TYPE == GeometryType::Box, "Entity geometry type is not supported!");

    using TOrthoTreeCore::TOrthoTreeCore;

    using NodeID = typename Core::NodeID;
    using NodeIDCR = typename Core::NodeIDCR;
    using NodeValue = Core::NodeValue;

  protected: // Aid struct to partitioning and distance ordering
    template<typename T>
    using DimArray = std::array<T, GA::DIMENSION_NO>;

  public:
    // Insert entity into the tree, if there is no entity within the same location by tolerance.
    bool InsertUnique(
      EA::Geometry const& entityGeometry,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      InsertionMode insertionMode = InsertionMode::Balanced)
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed)
    {
      if (Core::Contains(entityGeometry, entities, tolerance))
        return false;

      auto const entityID = EntityID(EA::GetEntityCount(entities));
      return insertionMode == InsertionMode::Balanced ? Core::Insert(entityID, entityGeometry, entities)
                                                      : Core::InsertIntoLeaf(entityID, entityGeometry, insertionMode);
    }

    // Insert entity into the tree, if there is no entity within the same location by tolerance.
    bool InsertUnique(
      EntityID entityID,
      EA::Geometry const& entityGeometry,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      InsertionMode insertionMode = InsertionMode::Balanced)
      requires(EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
    {
      if (Core::Contains(entityGeometry, entities, tolerance))
        return false;

      return insertionMode == InsertionMode::Balanced ? Core::Insert(entityID, entityGeometry, entities)
                                                      : Core::InsertIntoLeaf(entityID, entityGeometry, insertionMode);
    }


  public:
    constexpr TBox GetNodeBox(NodeValue nodeValue) const noexcept { return detail::ConvertBox<GA, FloatGA>(Core::GetNodeBox(nodeValue)); }


    // Node interface
#ifdef ORTHOTREE__PUBLIC_NODE_INTERFACE
  public:
#else
  protected:
#endif

    // Visit nodes in breadth first order
    constexpr void TraverseNodesBreadthFirst(auto&& procedure, NodeValue rootNodeValue) const
    {
      if (Core::GetNodeCount() == 0)
        return;

      auto queue = std::queue<NodeValue>();
      queue.push(rootNodeValue);
      while (!queue.empty())
      {
        auto const nodeValue = queue.front();
        queue.pop();

        auto const traverseControl = procedure(nodeValue);
        switch (traverseControl)
        {
        case TraverseControl::Terminate: return;
        case TraverseControl::SkipChildren: continue;
        case TraverseControl::Continue:
          for (NodeIDCR childNodeID : Core::GetNodeChildren(nodeValue))
            queue.push(Core::GetNodeValue(childNodeID));

          break;
        }
      }
    }

    // Visit nodes in depth first order
    constexpr void TraverseNodesDepthFirst(auto&& procedure, NodeValue pRootValue) const
    {
      if (Core::GetNodeCount() == 0)
        return;

      auto nodeStack = std::vector<NodeValue>{};
      nodeStack.reserve(64);
      nodeStack.push_back(pRootValue);

      while (!nodeStack.empty())
      {
        auto const currentNodeValue = nodeStack.back();
        nodeStack.pop_back();

        auto const control = procedure(currentNodeValue);
        switch (control)
        {
        case TraverseControl::Terminate: return;
        case TraverseControl::SkipChildren: continue;
        case TraverseControl::Continue: {
          for (auto const& childNodeID : Core::GetNodeChildren(currentNodeValue))
          {
            nodeStack.push_back(Core::GetNodeValue(childNodeID));
          }
          break;
        }
        }
      }
    }

    // Visit nodes in priority order
    constexpr void TraverseNodesByPriority(auto&& procedure, auto&& priorityCalculator, NodeValue rootNodeValue) const
    {
      if (Core::GetNodeCount() == 0)
        return;

      using TPriorityResult = std::invoke_result_t<decltype(priorityCalculator), NodeValue>;
      using TPriority = typename detail::IsStdOptional<TPriorityResult>::BaseType;

      auto constexpr GetValue = [](auto const& pr) noexcept -> TPriority {
        if constexpr (detail::IsStdOptionalV<TPriorityResult>)
          return *pr;
        else
          return pr;
      };

      struct PrioritizedNode
      {
        NodeValue nodeValue;
        TPriority priority;

        constexpr auto operator<=>(PrioritizedNode const& other) const noexcept { return priority <=> other.priority; }
      };

      auto nodePriority = priorityCalculator(rootNodeValue);
      if constexpr (detail::IsStdOptionalV<TPriorityResult>)
      {
        if (!nodePriority)
          return;
      }

      auto nodesToProceed = std::priority_queue<PrioritizedNode, std::vector<PrioritizedNode>, std::greater<PrioritizedNode>>();
      nodesToProceed.push({ rootNodeValue, GetValue(nodePriority) });
      while (!nodesToProceed.empty())
      {
        auto const [nodeValue, priority] = nodesToProceed.top();
        nodesToProceed.pop();

        auto const control = procedure(nodeValue, priority);
        switch (control)
        {
        case TraverseControl::Terminate: return;
        case TraverseControl::SkipChildren: continue;
        case TraverseControl::Continue: break;
        }

        for (NodeIDCR childNodeID : Core::GetNodeChildren(nodeValue))
        {
          auto const& childNodeValue = Core::GetNodeValue(childNodeID);
          auto childNodePriority = priorityCalculator(childNodeValue);

          if constexpr (detail::IsStdOptionalV<TPriorityResult>)
          {
            if (!childNodePriority)
              continue;
          }

          nodesToProceed.push({ childNodeValue, GetValue(childNodePriority) });
        }
      }
    }

    // Visit nodes in breadth first order (procedure requires node interface)
    constexpr void TraverseNodesBreadthFirst(auto&& procedure) const
    {
      if (Core::GetNodeCount() == 0)
        return;

      TraverseNodesBreadthFirst(std::forward<decltype(procedure)>(procedure), Core::GetRootNodeValue());
    }

    // Visit nodes in depth first order (procedure requires node interface)
    constexpr void TraverseNodesDepthFirst(auto&& procedure) const
    {
      if (Core::GetNodeCount() == 0)
        return;

      TraverseNodesDepthFirst(std::forward<decltype(procedure)>(procedure), Core::GetRootNodeValue());
    }

    // Visit nodes in priority order (procedure and priorityCalculator require node interface)
    constexpr void TraverseNodesByPriority(auto&& procedure, auto&& priorityCalculator) const
    {
      if (Core::GetNodeCount() == 0)
        return;

      TraverseNodesByPriority(
        std::forward<decltype(procedure)>(procedure), std::forward<decltype(priorityCalculator)>(priorityCalculator), Core::GetRootNodeValue());
    }

  public:
    // Visit entities in breadth first order
    // Accepted procedure signature: TraverseControl(auto const& entitiesInNode, TBox const& nodeBox). Where entitiesInNode is iterable of EntityID.
    constexpr void TraverseEntitiesBreadthFirst(auto&& procedure) const
    {
      TraverseNodesBreadthFirst([&, this](auto const nodeValue) { return procedure(Core::GetNodeEntities(nodeValue), GetNodeBox(nodeValue)); });
    }

    // Visit entities in depth first order
    // Accepted procedure signature: TraverseControl(auto const& entitiesInNode, TBox const& nodeBox). Where entitiesInNode is iterable of EntityID.
    constexpr void TraverseEntitiesDepthFirst(auto&& procedure) const
    {
      TraverseNodesDepthFirst([&, this](auto const nodeValue) { return procedure(Core::GetNodeEntities(nodeValue), GetNodeBox(nodeValue)); });
    }

    // Visit entities in priority order
    // Accepted procedure signature: TraverseControl(auto const& entitiesInNode, TBox const& nodeBox, TPriorityValue priority). Where entitiesInNode
    // is iterable of EntityID. Accepted priorityCalculator signature: TPriority(TBox const& nodeBox).
    //   Where TPriority is TPriorityValue or std::optional<TPriorityValue>. TPriorityValue is any type that is comparable by operator<. If it is
    //   wrapped in std::optional, nodes with std::nullopt priority will be skipped.
    constexpr void TraverseEntitiesByPriority(auto&& procedure, auto&& priorityCalculator) const
    {
      TraverseNodesByPriority(
        [&, this](auto const nodeValue, auto const& priority) { return procedure(Core::GetNodeEntities(nodeValue), GetNodeBox(nodeValue), priority); },
        [&, this](auto const nodeValue) { return priorityCalculator(GetNodeBox(nodeValue)); });
    }

    // Collect all item id, traversing the tree in breadth-first search order
    std::vector<EntityID> GetEntitiesBreadthFirst(NodeIDCR rootNodeID = Core::GetRootNodeID(), bool shouldSortInsideNodes = false) const
    {
      auto entityIDs = std::vector<EntityID>();
      if (Core::GetNodeCount() == 0)
        return entityIDs;

      TraverseNodesBreadthFirst(
        [&, this](auto const nodeValue) {
          auto const& entities = Core::GetNodeEntities(nodeValue);
          auto const entityIDsSize = entityIDs.size();
          entityIDs.insert(entityIDs.end(), entities.begin(), entities.end());
          if (shouldSortInsideNodes)
            std::sort(entityIDs.begin() + entityIDsSize, entityIDs.end());

          return TraverseControl::Continue;
        },
        Core::GetNodeValue(rootNodeID));
      return entityIDs;
    }

  private:
    void CollectAllEntitiesInDFSRecursive(NodeValue parentNode, std::vector<EntityID>& foundEntities, bool shouldSortInsideNodes) const
    {
      auto const& entities = Core::GetNodeEntities(parentNode);
      auto const entityIDsSize = foundEntities.size();
      foundEntities.insert(foundEntities.end(), entities.begin(), entities.end());
      if (shouldSortInsideNodes)
        std::sort(foundEntities.begin() + entityIDsSize, foundEntities.end());

      for (NodeIDCR childKey : Core::GetNodeChildren(parentNode))
        CollectAllEntitiesInDFSRecursive(Core::GetNodeValue(childKey), foundEntities, shouldSortInsideNodes);
    }

  public:
    // Collect all entity id, traversing the tree in depth-first search pre-order
    std::vector<EntityID> GetEntitiesDepthFirst(NodeID parentKey = Core::GetRootNodeID(), bool shouldSortInsideNodes = false) const
    {
      auto entityIDs = std::vector<EntityID>{};
      if (Core::GetNodeCount() == 0)
        return entityIDs;

      CollectAllEntitiesInDFSRecursive(Core::GetNodeValue(parentKey), entityIDs, shouldSortInsideNodes);
      return entityIDs;
    }


    template<typename TTester, typename... TAgainst>
    static constexpr auto TestEntity(TTester const& tester, EntityID entityID, EntityContainerView entities, [[maybe_unused]] TAgainst&&... against)
    {
      if constexpr (std::is_same_v<TTester, std::monostate>)
      {
        return true;
      }
      else if constexpr (sizeof...(against) > 0 && std::is_invocable_v<TTester, EntityID, TAgainst...>)
      {
        return tester(entityID, std::forward<TAgainst>(against)...);
      }
      else if constexpr (sizeof...(against) > 0 && std::is_invocable_v<TTester, typename EA::Entity, TAgainst...>)
      {
        return tester(EA::GetEntity(entities, entityID), std::forward<TAgainst>(against)...);
      }
      else if constexpr (sizeof...(against) == 1 && std::is_invocable_v<TTester, TAgainst..., EntityID>)
      {
        return tester(std::forward<TAgainst>(against)..., entityID);
      }
      else if constexpr (sizeof...(against) == 1 && std::is_invocable_v<TTester, TAgainst..., typename EA::Entity>)
      {
        return tester(std::forward<TAgainst>(against)..., EA::GetEntity(entities, entityID));
      }
      else if constexpr (std::is_invocable_v<TTester, EntityID>)
      {
        return tester(entityID);
      }
      else if constexpr (std::is_invocable_v<TTester, typename EA::Entity>)
      {
        return tester(EA::GetEntity(entities, entityID));
      }
      else
      {
        static_assert(sizeof(TTester) == 0, "Unsupported tester signature");
      }
    }

  public: // Search functions
    // Pick search
    //
    // Accepted tester signatures:
    // * bool(EntityID) / bool(EntityID, TVector&)
    // * bool(Entity) / bool(Entity, TVector&)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PickSearch(
      TVector const& pickPoint, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      auto foundEntityIDs = std::vector<EntityID>();
      if (Core::GetNodeCount() == 0)
        return foundEntityIDs;

      auto const& pickPointF = detail::ConvertPoint<FloatGA, GA>(pickPoint);
      auto const rootNodeValue = Core::GetRootNodeValue();
      if (!FloatGA::DoesBoxContainPoint(Core::GetNodeMinPoint(rootNodeValue), Core::GetNodeSize(rootNodeValue), pickPointF, tolerance))
        return foundEntityIDs;

      foundEntityIDs.reserve(100);

      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        if (!FloatGA::DoesBoxContainPoint(Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue), pickPointF, tolerance))
          return TraverseControl::SkipChildren;

        auto const pointTest = [&, this](auto const entityID) {
          if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
          {
            return GA::ArePointsEqual(EA::GetGeometry(entities, entityID), pickPoint, tolerance);
          }
          else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
          {
            return GA::DoesBoxContainPoint(EA::GetGeometry(entities, entityID), pickPoint, tolerance);
          }
          else
          {
            static_assert(false, "Unsupported geometry type!");
          }
          ORTHOTREE_UNREACHABLE();
        };

        std::ranges::copy_if(Core::GetNodeEntities(nodeValue), std::back_inserter(foundEntityIDs), [&, this](auto const entityID) {
          if (!pointTest(entityID))
            return false;

          return TestEntity(tester, entityID, entities, pickPoint);
        });

        return TraverseControl::Continue;
      });

      return foundEntityIDs;
    }

  public:
    // Range search
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TVector&)
    // * bool(Entity)
    // * bool(Entity, TVector&)
    template<typename TTester = std::monostate>
    std::vector<EntityID> RangeSearch(
      TBox const& range,
      EntityContainerView entities,
      RangeSearchMode rangeSearchMode = RangeSearchMode::Inside,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TTester&& tester = {}) const
    {
      auto foundEntities = std::vector<EntityID>{};
      if (Core::GetNodeCount() == 0)
        return foundEntities;

      auto const& rangeF = detail::ConvertBox<FloatGA, GA>(range);

      // If the range is degenerate/inverted on any axis, return empty to remain consistent across all node geometries.
      bool isDegenerateRange = false;
      detail::static_for<GA::DIMENSION_NO>([&](auto dimensionID) noexcept {
        if (!(FloatGA::GetBoxMinC(rangeF, dimensionID) < FloatGA::GetBoxMaxC(rangeF, dimensionID)))
          isDegenerateRange = true;
      });
      if (isDegenerateRange)
        return foundEntities;

      auto const boxTest = [&, this](auto const entityID) {
        if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        {
          return GA::DoesBoxContainPoint(range, EA::GetGeometry(entities, entityID), tolerance);
        }
        else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
        {
          switch (rangeSearchMode)
          {
          case RangeSearchMode::Overlap: return GA::AreBoxesOverlappedStrict(range, EA::GetGeometry(entities, entityID), tolerance);
          case RangeSearchMode::Inside: return GA::AreBoxesOverlapped(range, EA::GetGeometry(entities, entityID), true, false, tolerance);
          }
        }
        else
        {
          static_assert(false, "Unsupported geometry type!");
        }
        ORTHOTREE_UNREACHABLE();
      };

      auto const& searchRangeMinPoint = FloatGA::GetBoxMinPoint(rangeF);
      auto const searchRangeSize = FloatGA::GetBoxSize(rangeF);
      auto const nodeOverlapTolerance = (EA::GEOMETRY_TYPE == GeometryType::Box && rangeSearchMode == RangeSearchMode::Overlap) ? -tolerance : tolerance;

      // Performance note: check root overlap/containment before DFS to avoid heap-allocating the traversal stack
      // on misses and to fast-path full-tree hits (direct GetEntityStorage copy on static cores, std::iota on
      // ContiguousIndex dynamic cores without a custom tester, or flat m_nodes scan otherwise). Removing this
      // fast path regresses full-world RangeSearch by >10x at N = 100k.
      auto const rootNodeValue = Core::GetRootNodeValue();
      auto const& rootMinPoint = Core::GetNodeMinPoint(rootNodeValue);
      auto const& rootSize = Core::GetNodeSize(rootNodeValue);
      if (!FloatGA::AreBoxesOverlappingByMinPoint(searchRangeMinPoint, searchRangeSize, rootMinPoint, rootSize, nodeOverlapTolerance))
        return foundEntities;

      if (FloatGA::DoesBoxContainBox(rangeF, rootMinPoint, rootSize, nodeOverlapTolerance))
      {
        if constexpr (requires(OrthoTreeQueryBase const& self) { self.Core::GetEntityStorage(); })
        {
          auto const& allEntities = Core::GetEntityStorage();
          if constexpr (std::is_same_v<TTester, std::monostate>)
          {
            foundEntities.assign(allEntities.begin(), allEntities.end());
          }
          else
          {
            foundEntities.reserve(allEntities.size());
            std::ranges::copy_if(allEntities, std::back_inserter(foundEntities), [&, this](auto const entityID) {
              return TestEntity(tester, entityID, entities, range);
            });
          }
          return foundEntities;
        }
        else if constexpr (requires(OrthoTreeQueryBase const& self) { self.Core::GetNodes(); })
        {
          auto const entityCount = EA::GetEntityCount(entities);
          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex && std::is_same_v<TTester, std::monostate>)
          {
            foundEntities.resize(entityCount);
            std::iota(foundEntities.begin(), foundEntities.end(), EntityID{});
            return foundEntities;
          }
          else
          {
            foundEntities.reserve(entityCount);
            for (auto const& [nodeID, node] : Core::GetNodes())
            {
              auto const& nodeEntities = node.GetEntities();
              if constexpr (std::is_same_v<TTester, std::monostate>)
              {
                foundEntities.insert(foundEntities.end(), nodeEntities.begin(), nodeEntities.end());
              }
              else
              {
                std::ranges::copy_if(nodeEntities, std::back_inserter(foundEntities), [&, this](auto const entityID) {
                  return TestEntity(tester, entityID, entities, range);
                });
              }
            }
            return foundEntities;
          }
        }
      }

      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        auto const& nodeMinPoint = Core::GetNodeMinPoint(nodeValue);
        auto const& nodeSize = Core::GetNodeSize(nodeValue);
        if (!FloatGA::AreBoxesOverlappingByMinPoint(searchRangeMinPoint, searchRangeSize, nodeMinPoint, nodeSize, nodeOverlapTolerance))
          return TraverseControl::SkipChildren;

        if (FloatGA::DoesBoxContainBox(rangeF, nodeMinPoint, nodeSize, nodeOverlapTolerance))
        {
          if (nodeValue == rootNodeValue)
            foundEntities.reserve(EA::GetEntityCount(entities));

          TraverseNodesDepthFirst(
            [&, this](auto const childNodeValue) {
              auto const& childEntities = Core::GetNodeEntities(childNodeValue);
              if constexpr (std::is_same_v<TTester, std::monostate>)
              {
                foundEntities.insert(foundEntities.end(), childEntities.begin(), childEntities.end());
              }
              else
              {
                std::ranges::copy_if(childEntities, std::back_inserter(foundEntities), [&, this](auto const entityID) {
                  return TestEntity(tester, entityID, entities, range);
                });
              }
              return TraverseControl::Continue;
            },
            nodeValue);

          return TraverseControl::SkipChildren;
        }
        else
        {
          std::ranges::copy_if(Core::GetNodeEntities(nodeValue), std::back_inserter(foundEntities), [&, this](auto const entityID) {
            if (!boxTest(entityID))
              return false;

            return TestEntity(tester, entityID, entities, range);
          });
        }

        return TraverseControl::Continue;
      });

      return foundEntities;
    }

  private:
    static constexpr PlaneRelation GetEntityPlaneRelation(
      EA::Geometry const& entityGeometry, TScalar distanceOfOrigo, TVector const& planeNormal, TFloatScalar tolerance = GA::BASE_TOLERANCE) noexcept
    {
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
      {
        return GA::GetPointPlaneRelation(entityGeometry, distanceOfOrigo, planeNormal, tolerance);
      }
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
      {
        return FloatGA::GetBoxPlaneRelation(
          detail::ConvertBox<FloatGA, GA>(entityGeometry),
          static_cast<TFloatScalar>(distanceOfOrigo),
          detail::ConvertPoint<FloatGA, GA>(planeNormal),
          tolerance);
      }
      else
      {
        static_assert(false, "Unsupported geometry type for PlaneRelation!");
      }
      ORTHOTREE_UNREACHABLE();
    }

  public:
    // Hyperplane intersection
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneSearch(
      TScalar distanceOfOrigo, TVector const& planeNormal, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      assert(GA::IsNormalizedVector(planeNormal));

      auto results = std::vector<EntityID>{};
      auto const& planeNormalF = detail::ConvertPoint<FloatGA, GA>(planeNormal);
      auto const distanceOfOrigoF = static_cast<TFloatScalar>(distanceOfOrigo);
      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        if (FloatGA::GetBoxPlaneRelation(Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue), distanceOfOrigoF, planeNormalF, tolerance) != PlaneRelation::Hit)
          return TraverseControl::SkipChildren;

        for (auto const entityID : Core::GetNodeEntities(nodeValue))
          if (GetEntityPlaneRelation(EA::GetGeometry(entities, entityID), distanceOfOrigo, planeNormal, tolerance) == PlaneRelation::Hit)
            if (TestEntity(tester, entityID, entities, distanceOfOrigo, planeNormal))
              results.emplace_back(entityID);

        return TraverseControl::Continue;
      });

      return results;
    }

    // Hyperplane intersection using built-in plane
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneSearch(TPlane const& plane, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return PlaneSearch(GA::GetPlaneOrigoDistance(plane), GA::GetPlaneNormal(plane), entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane intersection using built-in plane (same as PlaneSearch())
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneIntersection(
      TScalar distanceOfOrigo, TVector const& planeNormal, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return PlaneSearch(distanceOfOrigo, planeNormal, entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane intersection using built-in plane (same as PlaneSearch())
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneIntersection(
      TPlane const& plane, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return PlaneSearch(plane, entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane segmentation, get all elements in positive side (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlanePositiveSegmentation(
      TScalar distanceOfOrigo, TVector const& planeNormal, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      assert(GA::IsNormalizedVector(planeNormal));

      auto results = std::vector<EntityID>{};
      auto const& planeNormalF = detail::ConvertPoint<FloatGA, GA>(planeNormal);
      auto const distanceOfOrigoF = static_cast<TFloatScalar>(distanceOfOrigo);
      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        auto const nodeRelation =
          FloatGA::GetBoxPlaneRelation(Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue), distanceOfOrigoF, planeNormalF, tolerance);

        switch (nodeRelation)
        {
        case PlaneRelation::Negative: return TraverseControl::SkipChildren;
        case PlaneRelation::Positive:
          TraverseNodesDepthFirst(
            [&, this](auto const childNodeValue) {
              if constexpr (std::is_same_v<std::monostate, TTester>)
              {
                std::ranges::copy(Core::GetNodeEntities(childNodeValue), std::back_inserter(results));
              }
              else
              {
                std::ranges::copy_if(Core::GetNodeEntities(childNodeValue), std::back_inserter(results), [&, this](auto const entityID) {
                  return TestEntity(tester, entityID, entities, distanceOfOrigo, planeNormal);
                });
              }
              return TraverseControl::Continue;
            },
            nodeValue);
          return TraverseControl::SkipChildren;

        case PlaneRelation::Hit:
          for (auto const entityID : Core::GetNodeEntities(nodeValue))
          {
            auto const entityRelation = GetEntityPlaneRelation(EA::GetGeometry(entities, entityID), distanceOfOrigo, planeNormal, tolerance);
            if (entityRelation == PlaneRelation::Negative)
              continue;

            if (TestEntity(tester, entityID, entities, distanceOfOrigo, planeNormal))
              results.emplace_back(entityID);
          }
          return TraverseControl::Continue;
        }

        ORTHOTREE_UNREACHABLE();
      });

      return results;
    }

    // Hyperplane segmentation, get all elements in positive side (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlanePositiveSegmentation(
      TPlane const& plane, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return PlanePositiveSegmentation(GA::GetPlaneOrigoDistance(plane), GA::GetPlaneNormal(plane), entities, tolerance, std::forward<TTester>(tester));
    }

    // Get all entities which relation is positive or intersected by the given space boundary planes
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TPlane)
    // * bool(Entity)
    // * bool(Entity, TPlane)
    template<typename TTester = std::monostate>
    std::vector<EntityID> FrustumCulling(
      std::span<TPlane const> const& boundaryPlanes, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      auto results = std::vector<EntityID>{};
      if (boundaryPlanes.empty() || Core::GetNodeCount() == 0)
        return results;

      assert(std::all_of(boundaryPlanes.begin(), boundaryPlanes.end(), [](auto const& plane) -> bool {
        return GA::IsNormalizedVector(GA::GetPlaneNormal(plane));
      }));

      struct ConvertedPlane
      {
        TFloatScalar origoDistance;
        NodeVector normal;
      };
      std::conditional_t<std::is_same_v<FloatGA, GA>, std::monostate, std::vector<ConvertedPlane>> convertedPlanes;
      if constexpr (!std::is_same_v<FloatGA, GA>)
      {
        convertedPlanes.reserve(boundaryPlanes.size());
        for (auto const& plane : boundaryPlanes)
          convertedPlanes.push_back(
            ConvertedPlane{ static_cast<TFloatScalar>(GA::GetPlaneOrigoDistance(plane)), detail::ConvertPoint<FloatGA, GA>(GA::GetPlaneNormal(plane)) });
      }

      auto const selector = [&, this](auto const nodeValue) -> PlaneRelation {
        auto const& nodeMinPoint = Core::GetNodeMinPoint(nodeValue);
        auto const& nodeSize = Core::GetNodeSize(nodeValue);
        bool hasHit = false;

        if constexpr (std::is_same_v<FloatGA, GA>)
        {
          for (auto const& plane : boundaryPlanes)
          {
            auto const relation = FloatGA::GetBoxPlaneRelation(
              nodeMinPoint, nodeSize, static_cast<TFloatScalar>(GA::GetPlaneOrigoDistance(plane)), GA::GetPlaneNormal(plane), tolerance);
            switch (relation)
            {
            case PlaneRelation::Hit: hasHit = true; break;
            case PlaneRelation::Negative: return PlaneRelation::Negative;
            case PlaneRelation::Positive: break;
            }
          }
        }
        else
        {
          for (auto const& plane : convertedPlanes)
          {
            auto const relation = FloatGA::GetBoxPlaneRelation(nodeMinPoint, nodeSize, plane.origoDistance, plane.normal, tolerance);
            switch (relation)
            {
            case PlaneRelation::Hit: hasHit = true; break;
            case PlaneRelation::Negative: return PlaneRelation::Negative;
            case PlaneRelation::Positive: break;
            }
          }
        }
        return hasHit ? PlaneRelation::Hit : PlaneRelation::Positive;
      };

      auto const procedure = [&, this](auto const nodeValue) {
        switch (selector(nodeValue))
        {
        case PlaneRelation::Negative: return TraverseControl::SkipChildren;
        case PlaneRelation::Positive:
          TraverseNodesDepthFirst(
            [&, this](auto const childNodeValue) {
              std::ranges::copy(Core::GetNodeEntities(childNodeValue), std::back_inserter(results));
              return TraverseControl::Continue;
            },
            nodeValue);
          return TraverseControl::SkipChildren;
        case PlaneRelation::Hit: break;
        }

        for (auto const entityID : Core::GetNodeEntities(nodeValue))
        {
          bool isAnyOnNegativeSide = false;
          for (auto const& plane : boundaryPlanes)
          {
            auto const relation =
              GetEntityPlaneRelation(EA::GetGeometry(entities, entityID), GA::GetPlaneOrigoDistance(plane), GA::GetPlaneNormal(plane), tolerance);
            auto const isOnPositiveSideOrHit = [&, this](auto const planeRelation) {
              switch (planeRelation)
              {
              case PlaneRelation::Hit: return TestEntity(tester, entityID, entities, plane);
              case PlaneRelation::Negative: return false;
              case PlaneRelation::Positive: return true;
              }
              return false;
            }(relation);

            isAnyOnNegativeSide |= !isOnPositiveSideOrHit;
            if (isAnyOnNegativeSide)
              break;
          }

          if (!isAnyOnNegativeSide)
            results.emplace_back(entityID);
        }

        return TraverseControl::Continue;
      };

      TraverseNodesDepthFirst(procedure);

      return results;
    }

    struct FrustumCondition
    {
      std::vector<std::pair<TPlane, bool>> boundaryPlanes; // pair<plane, isCrossingAllowed>
    };

    struct RangeCondition
    {
      TBox range;
      RangeSearchMode rangeSearchMode = RangeSearchMode::Inside;
    };

    struct PlaneIntersectionCondition
    {
      TPlane plane;
      TFloatScalar tolerance = GA::BASE_TOLERANCE;
    };
    using EntityIDCondition = std::function<bool(EntityID)>;
    using EntityCondition = std::function<bool(typename EA::Entity)>;
    using QueryCondition = std::variant<FrustumCondition, RangeCondition, PlaneIntersectionCondition, EntityIDCondition, EntityCondition>;

    static constexpr QueryCondition ByWithin(TBox const& range) noexcept { return RangeCondition{ range, RangeSearchMode::Inside }; }
    static constexpr QueryCondition ByOverlaps(TBox const& range) noexcept { return RangeCondition{ range, RangeSearchMode::Overlap }; }
    static QueryCondition ByInFrustum(std::vector<std::pair<TPlane, bool>> boundaryPlanes) { return FrustumCondition{ std::move(boundaryPlanes) }; }
    static constexpr QueryCondition ByIntersecting(TPlane const& plane, TFloatScalar tolerance = GA::BASE_TOLERANCE) noexcept
    {
      return PlaneIntersectionCondition{ plane, tolerance };
    }
    template<typename TPredicate>
      requires(std::is_invocable_r_v<bool, TPredicate, EntityID> || std::is_invocable_r_v<bool, TPredicate, typename EA::Entity const&>)
    static QueryCondition BySatisfies(TPredicate&& condition)
    {
      if constexpr (std::is_invocable_r_v<bool, TPredicate, EntityID>)
        return EntityIDCondition(std::forward<TPredicate>(condition));
      else
        return EntityCondition(std::forward<TPredicate>(condition));
    }

    // Complex query with multiple conditions. The conditions are combined with logical AND by default, but can be switched to OR by template parameter.
    template<LogicalOperator OP = LogicalOperator::And>
    std::vector<EntityID> Query(auto const& conditions, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE) const
    {
      auto results = std::vector<EntityID>{};
      if (Core::GetNodeCount() == 0)
        return results;

      struct ConvertedPlane
      {
        TFloatScalar origoDistance;
        NodeVector normal;
      };
      struct ConvertedRange
      {
        NodeVector minPoint;
        NodeVector size;
      };
      using ConvertedCondition = std::variant<std::vector<ConvertedPlane>, ConvertedRange, ConvertedPlane, std::monostate>;

      auto convertedConditions = std::vector<ConvertedCondition>{};
      if constexpr (std::ranges::sized_range<decltype(conditions)>)
        convertedConditions.reserve(std::ranges::size(conditions));
      for (auto const& condition : conditions)
      {
        detail::VisitVariant(
          condition,
          [&](FrustumCondition const& frustumCondition) {
            std::vector<ConvertedPlane> planes;
            planes.reserve(frustumCondition.boundaryPlanes.size());
            for (auto const& [plane, isCrossingAllowed] : frustumCondition.boundaryPlanes)
            {
              (void)isCrossingAllowed;
              planes.push_back(
                ConvertedPlane{ static_cast<TFloatScalar>(GA::GetPlaneOrigoDistance(plane)),
                                detail::ConvertPoint<FloatGA, GA>(GA::GetPlaneNormal(plane)) });
            }
            convertedConditions.emplace_back(std::move(planes));
          },
          [&](RangeCondition const& rangeCondition) {
            auto const& rangeF = detail::ConvertBox<FloatGA, GA>(rangeCondition.range);
            convertedConditions.emplace_back(ConvertedRange{ FloatGA::GetBoxMinPoint(rangeF), FloatGA::GetBoxSize(rangeF) });
          },
          [&](PlaneIntersectionCondition const& planeCondition) {
            convertedConditions.emplace_back(
              ConvertedPlane{ static_cast<TFloatScalar>(GA::GetPlaneOrigoDistance(planeCondition.plane)),
                              detail::ConvertPoint<FloatGA, GA>(GA::GetPlaneNormal(planeCondition.plane)) });
          },
          [&](EntityIDCondition const&) { convertedConditions.emplace_back(std::monostate{}); },
          [&](EntityCondition const&) { convertedConditions.emplace_back(std::monostate{}); });
      }

      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        // Node selection

        auto const& nodeMinPoint = Core::GetNodeMinPoint(nodeValue);
        auto const& nodeSize = Core::GetNodeSize(nodeValue);

        bool isNodePassed = false;
        std::size_t condIdx = 0;
        for (auto const& condition : conditions)
        {
          auto const& converted = convertedConditions[condIdx++];
          auto const isNodePassedCondition = detail::VisitVariant(
            condition,
            [&](FrustumCondition const&) {
              auto const& planes = std::get<std::vector<ConvertedPlane>>(converted);
              for (auto const& plane : planes)
              {
                auto const relation = FloatGA::GetBoxPlaneRelation(nodeMinPoint, nodeSize, plane.origoDistance, plane.normal, tolerance);
                switch (relation)
                {
                case PlaneRelation::Hit: return true;
                case PlaneRelation::Negative: return false;
                case PlaneRelation::Positive: break;
                }
              }
              return true;
            },
            [&](RangeCondition const& rangeCondition) {
              auto const& convRange = std::get<ConvertedRange>(converted);
              auto const nodeOverlapTolerance =
                (EA::GEOMETRY_TYPE == GeometryType::Box && rangeCondition.rangeSearchMode == RangeSearchMode::Overlap) ? -tolerance : tolerance;
              return FloatGA::AreBoxesOverlappingByMinPoint(convRange.minPoint, convRange.size, nodeMinPoint, nodeSize, nodeOverlapTolerance);
            },
            [&](PlaneIntersectionCondition const& planeCondition) {
              auto const& convPlane = std::get<ConvertedPlane>(converted);
              return FloatGA::GetBoxPlaneRelation(nodeMinPoint, nodeSize, convPlane.origoDistance, convPlane.normal, planeCondition.tolerance) ==
                     PlaneRelation::Hit;
            },
            [&](EntityIDCondition const&) { return true; },
            [&](EntityCondition const&) { return true; });

          if constexpr (OP == LogicalOperator::Or)
          {
            isNodePassed |= isNodePassedCondition;
            if (isNodePassed)
              break;
          }
          else if constexpr (OP == LogicalOperator::And)
          {
            if (!isNodePassedCondition)
              return TraverseControl::SkipChildren;
          }
          else
          {
            static_assert(false, "Invalid logical operator");
          }
        }

        if constexpr (OP == LogicalOperator::Or)
        {
          if (!isNodePassed)
            return TraverseControl::SkipChildren;
        }


        // Entity selection

        for (auto const entityID : Core::GetNodeEntities(nodeValue))
        {
          bool isPassed = OP == LogicalOperator::And;
          for (auto const& condition : conditions)
          {
            auto const isConditionPassed = detail::VisitVariant(
              condition,
              [&](FrustumCondition const& frustumCondition) {
                for (auto const& [plane, isCrossingAllowed] : frustumCondition.boundaryPlanes)
                {
                  auto relation =
                    GetEntityPlaneRelation(EA::GetGeometry(entities, entityID), GA::GetPlaneOrigoDistance(plane), GA::GetPlaneNormal(plane), tolerance);
                  switch (relation)
                  {
                  case PlaneRelation::Hit:
                    if (!isCrossingAllowed)
                      return false;
                    break;
                  case PlaneRelation::Negative: return false;
                  case PlaneRelation::Positive: break;
                  }
                }
                return true;
              },
              [&](RangeCondition const& rangeCondition) {
                auto const& [range, rangeSearchMode] = rangeCondition;

                if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
                {
                  return GA::DoesBoxContainPoint(range, EA::GetGeometry(entities, entityID), tolerance);
                }
                else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
                {
                  switch (rangeSearchMode)
                  {
                  case RangeSearchMode::Inside: return GA::AreBoxesOverlapped(range, EA::GetGeometry(entities, entityID), true, false, tolerance);
                  case RangeSearchMode::Overlap: return GA::AreBoxesOverlappedStrict(range, EA::GetGeometry(entities, entityID), tolerance);
                  }
                  assert(false && "Unsupported range search mode!");
                  return false;
                }
                else
                {
                  static_assert(false, "Unsupported geometry type!");
                  return false;
                }
              },
              [&](PlaneIntersectionCondition const& planeCondition) {
                auto const& [plane, planeTolerance] = planeCondition;

                return GetEntityPlaneRelation(EA::GetGeometry(entities, entityID), GA::GetPlaneOrigoDistance(plane), GA::GetPlaneNormal(plane), planeTolerance) ==
                       PlaneRelation::Hit;
              },
              [&](EntityIDCondition const& entityIDTester) { return entityIDTester(entityID); },
              [&](EntityCondition const& entityTester) { return entityTester(EA::GetEntity(entities, entityID)); });

            if constexpr (OP == LogicalOperator::Or)
            {
              isPassed |= isConditionPassed;
              if (isPassed)
                break;
            }
            else if constexpr (OP == LogicalOperator::And)
            {
              if (!isConditionPassed)
              {
                isPassed = false;
                break;
              }
            }
            else
            {
              static_assert(false, "Invalid logical operator");
            }
          }

          if (isPassed)
            results.emplace_back(entityID);
        }

        return TraverseControl::Continue;
      });

      return results;
    }

  public: // K Nearest Neighbor
    // Get the precise distance between the entity and kNN's search point. Floating-point return value is required.
    using EntityDistanceFn = std::function<TFloatScalar(TVector const&, EntityID)>;

  private: // K Nearest Neighbor helpers
    static constexpr TFloatScalar GetValueWithToleranceUpper(TFloatScalar value, TFloatScalar tolerance = GA::BASE_TOLERANCE) noexcept
    {
      return std::fmax(tolerance, value * (TFloatScalar(1.0) + tolerance));
    }

    static constexpr TFloatScalar GetValueWithToleranceLower(TFloatScalar value, TFloatScalar tolerance = GA::BASE_TOLERANCE) noexcept
    {
      return value == 0 ? -tolerance : (value * (TFloatScalar(1.0) - tolerance));
    }

    struct EntityDistance
    {
      EntityID entityID;
      TFloatScalar distance;

      constexpr auto operator<=>(EntityDistance const& other) const noexcept { return distance <=> other.distance; }
      constexpr bool operator==(EntityDistance const& other) const noexcept { return distance == other.distance; }
    };

    struct EntityDistances
    {
      std::vector<EntityDistance> optimistic;
      std::vector<EntityDistance> pessimistic;
    };

    template<typename TEntityDistanceFn = std::monostate>
    static void AddEntityDistance(
      std::size_t neighborCount,
      TVector const& searchPoint,
      TEntityDistanceFn const& entityDistanceFn,
      auto const& nodeEntityIDs,
      EntityContainerView entities,
      TFloatScalar tolerance,
      EntityDistances& neighborEntities,
      TFloatScalar& farthestEntityDistance)
    {
      for (auto const entityID : nodeEntityIDs)
      {
        // Distances are compared as TFloatScalar: TScalar may be an integer type, whose distances are not integers
        TFloatScalar minDistance, minMaxDistance;
        if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        {
          minDistance = static_cast<TFloatScalar>(GA::Distance(searchPoint, EA::GetGeometry(entities, entityID)));
          minMaxDistance = minDistance;
        }
        else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
        {
          auto const pbd = GA::MinMaxDistance(searchPoint, EA::GetGeometry(entities, entityID), tolerance);
          minDistance = static_cast<TFloatScalar>(pbd.min);
          minMaxDistance = static_cast<TFloatScalar>(pbd.minMax);
        }
        else
        {
          static_assert(false, "Unsupported geometry type for kNN!");
        }

        if (!(minDistance <= farthestEntityDistance))
          continue;

        if constexpr (!std::is_same_v<TEntityDistanceFn, std::monostate>)
        {
          auto const entityDistanceResult = TestEntity(entityDistanceFn, entityID, entities, searchPoint);

          using ResultType = std::decay_t<decltype(entityDistanceResult)>;
          using OptionalTrait = typename detail::IsStdOptional<ResultType>;
          if constexpr (std::is_same_v<typename OptionalTrait::BaseType, bool> || OptionalTrait::value)
          {
            if (!entityDistanceResult)
              continue;
          }

          if constexpr (std::is_same_v<typename OptionalTrait::BaseType, TScalar> || std::is_same_v<typename OptionalTrait::BaseType, TFloatScalar>)
          {
            if constexpr (OptionalTrait::value)
              minDistance = static_cast<TFloatScalar>(*entityDistanceResult);
            else
              minDistance = static_cast<TFloatScalar>(entityDistanceResult);

            if (!(minDistance <= farthestEntityDistance))
              continue;

            minMaxDistance = minDistance;
          }
        }

        if (detail::isnan(minMaxDistance))
          continue;

        auto const shouldHeapify = neighborEntities.optimistic.size() == neighborCount - 1;
        neighborEntities.optimistic.push_back({ entityID, minDistance });
        neighborEntities.pessimistic.push_back({ entityID, minMaxDistance });
        if (neighborEntities.pessimistic.size() < neighborCount)
          continue;

        if (shouldHeapify)
        {
          std::ranges::make_heap(neighborEntities.optimistic);
          std::ranges::make_heap(neighborEntities.pessimistic);

          farthestEntityDistance = GetValueWithToleranceUpper(neighborEntities.pessimistic[0].distance, tolerance);
        }
        else
        {
          std::ranges::push_heap(neighborEntities.optimistic);

          std::ranges::push_heap(neighborEntities.pessimistic);
          std::ranges::pop_heap(neighborEntities.pessimistic);
          neighborEntities.pessimistic.pop_back();

          auto nthFarthestEntityDistanceLimit = GetValueWithToleranceUpper(neighborEntities.pessimistic.front().distance, tolerance);

          if (nthFarthestEntityDistanceLimit < farthestEntityDistance)
          {
            farthestEntityDistance = nthFarthestEntityDistanceLimit;

            bool pessimisticRemoved = false;
            while (!neighborEntities.optimistic.empty() && neighborEntities.optimistic.front().distance > farthestEntityDistance)
            {
              auto const removedEntityID = neighborEntities.optimistic.front().entityID;
              auto const it =
                std::ranges::find_if(neighborEntities.pessimistic, [removedEntityID](auto const& ed) { return ed.entityID == removedEntityID; });
              if (it != neighborEntities.pessimistic.end())
              {
                neighborEntities.pessimistic.erase(it);
                pessimisticRemoved = true;
              }
              std::ranges::pop_heap(neighborEntities.optimistic);
              neighborEntities.optimistic.pop_back();
            }

            if (pessimisticRemoved)
              std::ranges::make_heap(neighborEntities.pessimistic);
          }
        }
      }
    }

    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true>
    static constexpr std::vector<EntityID> ConvertEntityDistanceToList(std::vector<EntityDistance>& neighborEntities, std::size_t neighborNo)
    {
      auto entityIDs = std::vector<EntityID>();
      if (neighborEntities.empty())
        return entityIDs;

      if constexpr (SHOULD_SORT_ENTITIES_BY_DISTANCE)
      {
        if (neighborEntities.size() < neighborNo)
          std::sort(neighborEntities.begin(), neighborEntities.end());
        else
          std::sort_heap(neighborEntities.begin(), neighborEntities.end());
      }

      auto const entityNo = neighborEntities.size();
      entityIDs.resize(entityNo);
      for (std::size_t i = 0; i < entityNo; ++i)
        entityIDs[i] = neighborEntities[i].entityID;

      return entityIDs;
    }

    constexpr TFloatScalar GetNodeWallDistance(TVector const& searchPoint, NodeValue nodeValue, bool isInsideConsideredAsZero) const noexcept
    {
      return FloatGA::GetBoxWallDistance(
        detail::ConvertPoint<FloatGA, GA>(searchPoint), Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue), isInsideConsideredAsZero);
    }

  public:
    // Get K Nearest Neighbor sorted by distance (point distance should be less than maxDistanceWithin, it is used as a Tolerance check). It may
    // results more element than neighborCount, if those are in equal distance (point-like) or possible hit (box-like).
    //
    // Accepted entityDistanceFn signatures:
    // * ReturnType(EntityID)
    // * ReturnType(EntityID, TVector)
    // * ReturnType(Entity)
    // * ReturnType(Entity, TVector)
    // where ReturnType is bool | TScalar | TFloatScalar | std::optional<TScalar> | std::optional<TFloatScalar>
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TEntityDistanceFn = std::monostate>
    std::vector<EntityID> GetNearestNeighbors(
      TVector const& searchPoint,
      std::size_t neighborCount,
      TScalar maxDistanceWithin,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TEntityDistanceFn&& entityDistanceFn = {}) const
    {
      assert(neighborCount > 0 && "At least one neighbor must be requested!");
      if (neighborCount == 0 || Core::GetNodeCount() == 0)
        return {};
      if constexpr (std::is_floating_point_v<TScalar>)
      {
        if (detail::isnan(maxDistanceWithin))
          return {};
      }
      if (maxDistanceWithin < TScalar(0))
        return {};

      auto neighborEntities = EntityDistances{};
      neighborEntities.optimistic.reserve(neighborCount + 4);
      neighborEntities.pessimistic.reserve(neighborCount);

      // farthestEntityDistance already contains the numerical tolerance
      auto farthestEntityDistance = maxDistanceWithin == std::numeric_limits<TScalar>::max()
                                    ? std::numeric_limits<TFloatScalar>::max()
                                    : GetValueWithToleranceUpper(static_cast<TFloatScalar>(maxDistanceWithin), tolerance);
      TraverseNodesByPriority(
        [&, this](auto const nodeValue, TFloatScalar nodeDistance) -> TraverseControl {
          if (!(nodeDistance <= farthestEntityDistance))
            return TraverseControl::Terminate;

          AddEntityDistance(
            neighborCount, searchPoint, entityDistanceFn, Core::GetNodeEntities(nodeValue), entities, tolerance, neighborEntities, farthestEntityDistance);

          return TraverseControl::Continue;
        },
        [&, this](auto const nodeValue) -> std::optional<TFloatScalar> {
          auto wallDistance = GetNodeWallDistance(searchPoint, nodeValue, true);
          if (!(wallDistance <= farthestEntityDistance))
            return std::nullopt;

          return wallDistance;
        });

      return ConvertEntityDistanceToList<SHOULD_SORT_ENTITIES_BY_DISTANCE>(neighborEntities.optimistic, neighborCount);
    }

    // Get K Nearest Neighbor sorted by distance
    //
    // Accepted entityDistanceFn signatures:
    // * bool(EntityID)
    // * bool(EntityID, TVector)
    // * bool(Entity)
    // * bool(Entity, TVector)
    // * std::optional<TScalar>(EntityID)
    // * std::optional<TScalar>(EntityID, TVector)
    // * std::optional<TScalar>(Entity)
    // * std::optional<TScalar>(Entity, TVector)
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TEntityDistanceFn = std::monostate>
    std::vector<EntityID> GetNearestNeighbors(
      TVector const& searchPoint,
      std::size_t neighborNo,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TEntityDistanceFn&& entityDistanceFn = {}) const
    {
      return GetNearestNeighbors<SHOULD_SORT_ENTITIES_BY_DISTANCE>(
        searchPoint, neighborNo, std::numeric_limits<TScalar>::max(), entities, tolerance, std::forward<TEntityDistanceFn>(entityDistanceFn));
    }


  public:
    // Client-defined Collision detector based on indexes. AABB intersection is executed independently from this checker.
    using FCollisionDetector = std::function<bool(EntityID, EntityID)>;

    template<typename T>
    static constexpr bool IS_EXEC_MODE_V =
      std::is_same_v<std::remove_cvref_t<T>, SeqExec> || std::is_same_v<std::remove_cvref_t<T>, ExecutionTags::Parallel>;

    template<typename T>
    static constexpr bool IS_COLLISION_DETECTOR_CALLABLE_V = !std::is_convertible_v<std::remove_cvref_t<T>, TFloatScalar> && !IS_EXEC_MODE_V<T> &&
                                                             std::is_invocable_r_v<bool, std::remove_cvref_t<T> const&, EntityID, EntityID>;

  private:
    template<typename T>
    static consteval bool IsCollisionDetectorArg() noexcept
    {
      using Decayed = std::remove_cvref_t<T>;
      if constexpr (std::is_same_v<Decayed, std::monostate> || std::is_same_v<Decayed, std::nullopt_t> || std::is_same_v<Decayed, std::nullptr_t>)
        return true;
      else if constexpr (detail::IsStdOptionalV<Decayed>)
        return IS_COLLISION_DETECTOR_CALLABLE_V<typename Decayed::value_type>;
      else
        return IS_COLLISION_DETECTOR_CALLABLE_V<Decayed>;
    }

  public:
    template<typename T>
    static constexpr bool IS_COLLISION_DETECTOR_ARG_V = IsCollisionDetectorArg<T>();

  private:
#ifdef ORTHOTREE__LARGE_DATASET
    using CollisionFlatIndex = std::uint64_t;
#else
    using CollisionFlatIndex = std::uint32_t;
#endif
    static constexpr CollisionFlatIndex INVALID_COLLISION_FLAT_INDEX = std::numeric_limits<CollisionFlatIndex>::max();

    static constexpr std::size_t COLLISION_BUCKET_THRESHOLD = 24;
    static constexpr std::size_t COLLISION_FAT_LEAF_CACHE_THRESHOLD = COLLISION_BUCKET_THRESHOLD * 4;
    static constexpr std::size_t COLLISION_LEAF_CROSS_DIRECT_MAX_PAIRS = 32;
    static constexpr std::size_t COLLISION_LEAF_BOX_CULL_MIN_ENTITIES = 4;
    static constexpr int COLLISION_SAH_BIN_COUNT = 8;
    static constexpr int COLLISION_MAX_MINI_BVH_DEPTH = 24;
    static constexpr std::size_t COLLISION_PARALLEL_MIN_ENTITIES = 2048;
    static constexpr std::size_t COLLISION_PARALLEL_PACK_MIN_ENTITIES = 4096;
    static constexpr std::size_t COLLISION_LARGE_LEAF_CHUNK_SIZE = 128;

    static constexpr bool SHOULD_CACHE_COLLISION_GEOMETRY_INLINE = std::is_trivially_copyable_v<EntityGeometry> && sizeof(EntityGeometry) <= 64;

    struct CachedCollisionEntityInline
    {
      EntityGeometry geometry;
      EntityID id;
    };

    struct CachedCollisionEntityRef
    {
      EntityID id;
    };

    using CachedCollisionEntity = std::conditional_t<SHOULD_CACHE_COLLISION_GEOMETRY_INLINE, CachedCollisionEntityInline, CachedCollisionEntityRef>;

    struct FlatCollisionNode
    {
      NodeBox box = FloatGA::MakeBoxInverted();
      CollisionFlatIndex dataBegin = 0;          // childBegin if internal, entityBegin if leaf
      CollisionFlatIndex subtreeEntityCount = 0; // entityCount if leaf, total subtree entities if internal
      uint32_t origChildCount = 0;               // 0 if leaf
      bool hasOwnChild = false;                  // totalChildCount = origChildCount + hasOwnChild
      bool canChildrenOverlap = false;

      constexpr bool IsLeaf() const noexcept { return origChildCount == 0; }
      constexpr uint32_t TotalChildCount() const noexcept { return origChildCount + (hasOwnChild ? 1u : 0u); }
      constexpr CollisionFlatIndex GetChildIndex(uint32_t childNo) const noexcept { return dataBegin + childNo; }
      constexpr CollisionFlatIndex GetOwnChildIndex() const noexcept { return dataBegin + origChildCount; }
      constexpr detail::SequenceView<CollisionFlatIndex> GetChildIndices() const noexcept
      {
        return detail::SequenceView<CollisionFlatIndex>(dataBegin, dataBegin + TotalChildCount());
      }
      constexpr detail::SequenceView<CollisionFlatIndex> GetOrigChildIndices() const noexcept
      {
        return detail::SequenceView<CollisionFlatIndex>(dataBegin, dataBegin + origChildCount);
      }
      constexpr CollisionFlatIndex EntityBegin() const noexcept { return dataBegin; }
      constexpr CollisionFlatIndex EntityCount() const noexcept { return IsLeaf() ? subtreeEntityCount : CollisionFlatIndex(0); }
    };

    struct FlatCollisionTree
    {
      std::vector<FlatCollisionNode> nodes;
      std::vector<CachedCollisionEntity> entities;

      std::span<CachedCollisionEntity const> GetSlice(FlatCollisionNode const& node) const noexcept
      {
        return std::span<CachedCollisionEntity const>(entities.data() + node.EntityBegin(), static_cast<std::size_t>(node.EntityCount()));
      }
    };

    struct CollisionPairFrame
    {
      CollisionFlatIndex idxA;
      CollisionFlatIndex idxB;
    };

    struct CollisionFlatOrigFrame
    {
      CollisionFlatIndex flatIdx;
      NodeValue origNode;
      NodeBox origBox;
    };

    struct LazyCollisionCache
    {
      FlatCollisionTree flat;
      std::conditional_t<std::is_integral_v<NodeValue>, std::vector<CollisionFlatIndex>, std::unordered_map<NodeValue, CollisionFlatIndex>> nodeToFlat;

      CollisionFlatIndex GetOrBuild(OrthoTreeQueryBase const& tree, NodeValue nodeValue, EntityContainerView entities)
      {
        if constexpr (std::is_integral_v<NodeValue>)
        {
          if (nodeToFlat.empty())
            nodeToFlat.assign(tree.Core::GetNodeCount(), INVALID_COLLISION_FLAT_INDEX);

          auto const idx = static_cast<std::size_t>(nodeValue);
          if (nodeToFlat[idx] != INVALID_COLLISION_FLAT_INDEX)
            return nodeToFlat[idx];
        }
        else
        {
          auto const it = nodeToFlat.find(nodeValue);
          if (it != nodeToFlat.end())
            return it->second;
        }

        auto const& nodeEntities = tree.Core::GetNodeEntities(nodeValue);
        auto const entityBegin = static_cast<CollisionFlatIndex>(flat.entities.size());
        auto const entityCount = static_cast<CollisionFlatIndex>(nodeEntities.size());

        auto leafBox = FloatGA::MakeBoxInverted();
        for (auto const eid : nodeEntities)
        {
          auto const ce = MakeCachedCollisionEntity(entities, eid);
          detail::UniteInBox<FloatGA, GA>(leafBox, GetCachedCollisionGeometry(ce, entities));
          flat.entities.push_back(ce);
        }

        auto const flatIdx = static_cast<CollisionFlatIndex>(flat.nodes.size());
        FlatCollisionNode leafNode{};
        leafNode.box = leafBox;
        leafNode.dataBegin = entityBegin;
        leafNode.subtreeEntityCount = entityCount;
        flat.nodes.push_back(leafNode);

        if (entityCount > COLLISION_BUCKET_THRESHOLD)
          SubdivideCollisionLeaf(flat, flatIdx, entities);

        if constexpr (std::is_integral_v<NodeValue>)
          nodeToFlat[static_cast<std::size_t>(nodeValue)] = flatIdx;
        else
          nodeToFlat.emplace(nodeValue, flatIdx);

        return flatIdx;
      }
    };

    enum class CollisionWorkKind : uint8_t
    {
      SelfNode,
      PairNodes,
      LeafSelfChunk,
      LeafCrossChunkA,
      LeafCrossChunkB
    };

    struct CollisionWorkItem
    {
      CollisionWorkKind kind = CollisionWorkKind::SelfNode;
      CollisionFlatIndex idxA = 0;
      CollisionFlatIndex idxB = 0;
      CollisionFlatIndex chunkBegin = 0;
      CollisionFlatIndex chunkEnd = 0;
      uint64_t weight = 0;

      constexpr bool operator<(CollisionWorkItem const& other) const noexcept { return weight < other.weight; }
    };

    template<typename TDetector, typename TFn>
    static constexpr decltype(auto) DispatchCollisionDetector(TDetector const& detector, TFn&& fn)
    {
      using Decayed = std::remove_cvref_t<TDetector>;
      if constexpr (std::is_same_v<Decayed, std::monostate> || std::is_same_v<Decayed, std::nullopt_t> || std::is_same_v<Decayed, std::nullptr_t>)
        return fn(std::monostate{});
      else if constexpr (detail::IsStdOptionalV<Decayed>)
        return detector.has_value() ? DispatchCollisionDetector(*detector, std::forward<TFn>(fn)) : fn(std::monostate{});
      else if constexpr (std::is_pointer_v<Decayed> || detail::IsStdFunctionV<Decayed>)
        return static_cast<bool>(detector) ? fn(detector) : fn(std::monostate{});
      else
        return fn(detector);
    }

    static constexpr CachedCollisionEntity MakeCachedCollisionEntity([[maybe_unused]] EntityContainerView entities, EntityID id) noexcept
    {
      if constexpr (SHOULD_CACHE_COLLISION_GEOMETRY_INLINE)
        return CachedCollisionEntity{ EA::GetGeometry(entities, id), id };
      else
        return CachedCollisionEntity{ id };
    }

    static constexpr decltype(auto) GetCachedCollisionGeometry(CachedCollisionEntity const& e, [[maybe_unused]] EntityContainerView entities) noexcept
    {
      if constexpr (SHOULD_CACHE_COLLISION_GEOMETRY_INLINE)
        return (e.geometry);
      else
        return EA::GetGeometry(entities, e.id);
    }

    static constexpr NodeBox GetCollisionNodeBoxSafe(OrthoTreeQueryBase const& tree, NodeValue nodeValue) noexcept
    {
      return FloatGA::InflateBoxForRounding(tree.Core::GetNodeBox(nodeValue));
    }

    static constexpr NodeBox GetCollisionRootBoxSafe(OrthoTreeQueryBase const& tree, NodeValue rootNodeValue, [[maybe_unused]] EntityContainerView entities) noexcept
    {
      NodeBox rootBox;
      if constexpr (requires {
                      CONFIG::NODE_GEOMETRY_STORAGE;
                      CONFIG::ALLOW_OUT_OF_SPACE_INSERTION;
                    })
      {
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          rootBox = detail::ConvertBox<FloatGA, GA>(tree.GetBox());
          FloatGA::UniteBoxes(rootBox, tree.Core::GetNodeBox(rootNodeValue));
        }
        else
        {
          rootBox = tree.Core::GetNodeBox(rootNodeValue);
        }

        rootBox = FloatGA::InflateBoxForRounding(rootBox);

        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE != NodeGeometryStorage::MBR && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (!tree.Core::IsNodeEntitiesEmpty(rootNodeValue))
          {
            for (auto const eid : tree.Core::GetNodeEntities(rootNodeValue))
              detail::UniteInBox<FloatGA, GA>(rootBox, EA::GetGeometry(entities, eid));
          }
        }
      }
      else
      {
        rootBox = FloatGA::InflateBoxForRounding(tree.Core::GetNodeBox(rootNodeValue));
      }

      return rootBox;
    }

    static constexpr bool ShouldSplitCollisionA(FlatCollisionNode const& nodeA, FlatCollisionNode const& nodeB) noexcept
    {
      auto const extA = FloatGA::GetBoxExtentSum(nodeA.box);
      auto const extB = FloatGA::GetBoxExtentSum(nodeB.box);
      return extA > extB || (extA == extB && nodeA.subtreeEntityCount >= nodeB.subtreeEntityCount);
    }

    static constexpr bool AreNodeBoxesOverlappingForCollision(NodeBox const& a, NodeBox const& b, TFloatScalar tolerance) noexcept
    {
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        return FloatGA::AreBoxesWithinDistance(a, b, tolerance);
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
        return FloatGA::AreBoxesOverlappingWithTolerance(a, b, tolerance);
      else
        static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
    }

    static constexpr bool DoesEntityOverlapBoxForCollision(EntityGeometry const& geom, NodeBox const& box, TFloatScalar tolerance) noexcept
    {
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        return FloatGA::IsPointWithinBoxDistance(detail::ConvertPoint<FloatGA, GA>(geom), box, tolerance);
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
        return FloatGA::AreBoxesOverlappingWithTolerance(detail::ConvertBox<FloatGA, GA>(geom), box, tolerance);
      else
        static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
    }

    static constexpr bool AreEntitiesColliding(EntityGeometry const& a, EntityGeometry const& b, TFloatScalar tolerance) noexcept
    {
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
      {
        if (detail::isnan(tolerance))
          return false;
        return GA::ArePointsEqual(a, b, tolerance > TFloatScalar(0) ? tolerance : TFloatScalar(0));
      }
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
      {
        return GA::AreBoxesOverlappedStrict(a, b, tolerance);
      }
      else
      {
        static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
      }
    }

    static constexpr TFloatScalar GetEntityCenterC(EntityGeometry const& entityGeometry, dim_t dimensionID) noexcept
    {
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        return static_cast<TFloatScalar>(GA::GetPointC(entityGeometry, dimensionID));
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
      {
        if constexpr (requires { GA::GetBoxCenterC(entityGeometry, dimensionID); })
          return GA::GetBoxCenterC(entityGeometry, dimensionID);
        else
          return static_cast<TFloatScalar>(GA::GetBoxMinC(entityGeometry, dimensionID)) * TFloatScalar(0.5) +
                 static_cast<TFloatScalar>(GA::GetBoxMaxC(entityGeometry, dimensionID)) * TFloatScalar(0.5);
      }
      else
        static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
    }

    static constexpr TFloatScalar GetBoxSplitCostMetric(NodeBox const& box, [[maybe_unused]] bool useLinearMetric = false) noexcept
    {
      if constexpr (GA::DIMENSION_NO == 1)
      {
        return static_cast<TFloatScalar>(FloatGA::GetBoxMaxC(box, 0) - FloatGA::GetBoxMinC(box, 0));
      }
      else if constexpr (GA::DIMENSION_NO == 2)
      {
        return static_cast<TFloatScalar>(
          (FloatGA::GetBoxMaxC(box, 0) - FloatGA::GetBoxMinC(box, 0)) + (FloatGA::GetBoxMaxC(box, 1) - FloatGA::GetBoxMinC(box, 1)));
      }
      else if constexpr (GA::DIMENSION_NO == 3)
      {
        auto const dx = static_cast<TFloatScalar>(FloatGA::GetBoxMaxC(box, 0) - FloatGA::GetBoxMinC(box, 0));
        auto const dy = static_cast<TFloatScalar>(FloatGA::GetBoxMaxC(box, 1) - FloatGA::GetBoxMinC(box, 1));
        auto const dz = static_cast<TFloatScalar>(FloatGA::GetBoxMaxC(box, 2) - FloatGA::GetBoxMinC(box, 2));
        if (useLinearMetric)
          return dx + dy + dz;
        return dx * dy + dy * dz + dz * dx;
      }
      else
      {
        return FloatGA::GetBoxExtentSum(box);
      }
    }

    template<bool CANONICALIZE, bool SWAP_OUTPUT, typename TCollisionDetector>
    static constexpr void EmitCollisionPair(EntityID idA, EntityID idB, TCollisionDetector const& detector, std::vector<std::pair<EntityID, EntityID>>& out)
    {
      if constexpr (SWAP_OUTPUT)
        std::swap(idA, idB);

      if constexpr (CANONICALIZE && std::totally_ordered<EntityID>)
      {
        if (idB < idA)
          std::swap(idA, idB);
      }

      if constexpr (!std::is_same_v<TCollisionDetector, std::monostate>)
      {
        if (!detector(idA, idB))
          return;
      }

      out.emplace_back(idA, idB);
    }

    // In-place binary binned-SAH bucketizer (modeled on StaticBVHLinearCore::BuildBVH)
    static void SubdivideCollisionLeaf(FlatCollisionTree& flatTree, CollisionFlatIndex rootLeafIdx, EntityContainerView entities)
    {
      using FloatScalar = TFloatScalar;
      struct BuildTask
      {
        CollisionFlatIndex nodeIdx;
        int depth;
      };

      auto const initialNodeCount = flatTree.nodes.size();
      std::vector<BuildTask> buildStack;
      buildStack.reserve(64);
      buildStack.push_back({ rootLeafIdx, 0 });

      while (!buildStack.empty())
      {
        auto const [nodeIdx, depth] = buildStack.back();
        buildStack.pop_back();

        auto const begin = flatTree.nodes[nodeIdx].EntityBegin();
        auto const count = flatTree.nodes[nodeIdx].EntityCount();
        auto slice = std::span<CachedCollisionEntity>(flatTree.entities.data() + begin, static_cast<std::size_t>(count));

        auto finalizeLeaf = [&]() noexcept {
          auto box = FloatGA::MakeBoxInverted();
          for (auto const& e : slice)
            detail::UniteInBox<FloatGA, GA>(box, GetCachedCollisionGeometry(e, entities));
          flatTree.nodes[nodeIdx].box = box;
          flatTree.nodes[nodeIdx].subtreeEntityCount = count;
        };

        if (count <= COLLISION_BUCKET_THRESHOLD || depth >= COLLISION_MAX_MINI_BVH_DEPTH)
        {
          finalizeLeaf();
          continue;
        }

        std::array<FloatScalar, GA::DIMENSION_NO> cMin, cMax;
        cMin.fill(std::numeric_limits<FloatScalar>::max());
        cMax.fill(std::numeric_limits<FloatScalar>::lowest());
        for (auto const& e : slice)
        {
          auto const& geom = GetCachedCollisionGeometry(e, entities);
          for (dim_t d = 0; d < GA::DIMENSION_NO; ++d)
          {
            auto const c = GetEntityCenterC(geom, d);
            if (c < cMin[d])
              cMin[d] = c;
            if (c > cMax[d])
              cMax[d] = c;
          }
        }

        bool useLinearMetric = false;
        if constexpr (GA::DIMENSION_NO == 3)
        {
          int nonDegenerateAxes = 0;
          for (dim_t d = 0; d < 3; ++d)
          {
            auto const s = cMax[d] - cMin[d];
            if (detail::isfinite(s) && s > FloatScalar(0))
              ++nonDegenerateAxes;
          }
          useLinearMetric = (nonDegenerateAxes < 2);
        }

        dim_t bestAxis = 0;
        FloatScalar bestSplitPos = {};
        FloatScalar bestCost = std::numeric_limits<FloatScalar>::max();
        bool foundSplit = false;

        auto const evaluateAxis = [&](dim_t axis) noexcept {
          auto const axisSpan = cMax[axis] - cMin[axis];
          auto const scaleRef = std::max<FloatScalar>(FloatScalar(1), std::abs(cMin[axis]) + std::abs(cMax[axis]));
          if (!detail::isfinite(axisSpan) || !(axisSpan > std::numeric_limits<FloatScalar>::epsilon() * scaleRef))
            return;

          struct Bin
          {
            std::size_t count = 0;
            NodeBox bounds = FloatGA::MakeBoxInverted();
          };
          std::array<Bin, COLLISION_SAH_BIN_COUNT> bins{};

          auto const invSpan = FloatScalar(COLLISION_SAH_BIN_COUNT) / axisSpan;
          for (auto const& e : slice)
          {
            auto const& geom = GetCachedCollisionGeometry(e, entities);
            auto const c = GetEntityCenterC(geom, axis);
            int binIdx = 0;
            if (detail::isfinite(c))
              binIdx = std::clamp(static_cast<int>((c - cMin[axis]) * invSpan), 0, COLLISION_SAH_BIN_COUNT - 1);
            ++bins[binIdx].count;
            detail::UniteInBox<FloatGA, GA>(bins[binIdx].bounds, geom);
          }

          std::array<FloatScalar, COLLISION_SAH_BIN_COUNT - 1> leftMetric{};
          std::array<std::size_t, COLLISION_SAH_BIN_COUNT - 1> leftCount{};
          {
            auto prefixBox = FloatGA::MakeBoxInverted();
            std::size_t sum = 0;
            for (int i = 0; i < COLLISION_SAH_BIN_COUNT - 1; ++i)
            {
              sum += bins[i].count;
              leftCount[i] = sum;
              if (bins[i].count > 0)
                FloatGA::UniteBoxes(prefixBox, bins[i].bounds);
              leftMetric[i] = sum > 0 ? GetBoxSplitCostMetric(prefixBox, useLinearMetric) : FloatScalar(0);
            }
          }
          {
            auto suffixBox = FloatGA::MakeBoxInverted();
            std::size_t sum = 0;
            auto const binWidth = axisSpan / FloatScalar(COLLISION_SAH_BIN_COUNT);
            for (int i = COLLISION_SAH_BIN_COUNT - 1; i > 0; --i)
            {
              sum += bins[i].count;
              if (bins[i].count > 0)
                FloatGA::UniteBoxes(suffixBox, bins[i].bounds);

              auto const lCount = leftCount[i - 1];
              if (lCount == 0 || sum == 0)
                continue;

              auto const cost = FloatScalar(lCount) * leftMetric[i - 1] + FloatScalar(sum) * GetBoxSplitCostMetric(suffixBox, useLinearMetric);
              if (cost < bestCost)
              {
                bestCost = cost;
                bestAxis = axis;
                bestSplitPos = cMin[axis] + binWidth * FloatScalar(i);
                foundSplit = true;
              }
            }
          }
        };

        if constexpr (GA::DIMENSION_NO <= 4)
        {
          for (dim_t d = 0; d < GA::DIMENSION_NO; ++d)
            evaluateAxis(d);
        }
        else
        {
          dim_t bestCandidateAxis = 0;
          FloatScalar bestRelSpan = FloatScalar(-1);
          for (dim_t d = 0; d < GA::DIMENSION_NO; ++d)
          {
            auto const s = cMax[d] - cMin[d];
            auto const scaleRef = std::max<FloatScalar>(FloatScalar(1), std::abs(cMin[d]) + std::abs(cMax[d]));
            if (detail::isfinite(s) && detail::isfinite(scaleRef) && s > std::numeric_limits<FloatScalar>::epsilon() * scaleRef)
            {
              auto const relSpan = s / scaleRef;
              if (relSpan > bestRelSpan)
              {
                bestRelSpan = relSpan;
                bestCandidateAxis = d;
              }
            }
          }
          evaluateAxis(bestCandidateAxis);
          if (!foundSplit)
          {
            for (dim_t d = 0; d < GA::DIMENSION_NO && !foundSplit; ++d)
            {
              if (d != bestCandidateAxis)
                evaluateAxis(d);
            }
          }
        }

        if (!foundSplit)
        {
          finalizeLeaf();
          continue;
        }

        auto const partIt = std::partition(slice.begin(), slice.end(), [&](CachedCollisionEntity const& e) noexcept {
          return GetEntityCenterC(GetCachedCollisionGeometry(e, entities), bestAxis) < bestSplitPos;
        });
        auto const leftCount = static_cast<CollisionFlatIndex>(partIt - slice.begin());
        if (leftCount == 0 || leftCount == count)
        {
          finalizeLeaf();
          continue;
        }

        auto const rightCount = count - leftCount;
        auto const childBegin = static_cast<CollisionFlatIndex>(flatTree.nodes.size());

        flatTree.nodes[nodeIdx].dataBegin = childBegin;
        flatTree.nodes[nodeIdx].origChildCount = 2;
        flatTree.nodes[nodeIdx].hasOwnChild = false;
        flatTree.nodes[nodeIdx].canChildrenOverlap = true;

        FlatCollisionNode leftNode{};
        leftNode.dataBegin = begin;
        leftNode.subtreeEntityCount = leftCount;

        FlatCollisionNode rightNode{};
        rightNode.dataBegin = begin + leftCount;
        rightNode.subtreeEntityCount = rightCount;

        flatTree.nodes.push_back(leftNode);
        flatTree.nodes.push_back(rightNode);

        buildStack.push_back({ childBegin + 1, depth + 1 });
        buildStack.push_back({ childBegin, depth + 1 });
      }

      auto const rollUpNode = [&](CollisionFlatIndex idx) noexcept {
        auto& node = flatTree.nodes[idx];
        if (node.IsLeaf())
          return;

        auto mergedBox = FloatGA::MakeBoxInverted();
        CollisionFlatIndex totalEntities = 0;
        for (auto const cIdx : node.GetChildIndices())
        {
          auto const& child = flatTree.nodes[cIdx];
          if (child.subtreeEntityCount > 0)
          {
            FloatGA::UniteBoxes(mergedBox, child.box);
            totalEntities += child.subtreeEntityCount;
          }
        }
        node.box = mergedBox;
        node.subtreeEntityCount = totalEntities;
      };

      for (std::size_t i = flatTree.nodes.size(); i-- > initialNodeCount;)
        rollUpNode(static_cast<CollisionFlatIndex>(i));
      rollUpNode(rootLeafIdx);
    }

    template<typename TExecMode>
    static FlatCollisionTree BuildFlatCollisionTree(
      OrthoTreeQueryBase const& tree, EntityContainerView entities, TFloatScalar tolerance, [[maybe_unused]] TExecMode execMode)
    {
      FlatCollisionTree flatTree;
      auto const sourceNodeCount = tree.Core::GetNodeCount();
      if (sourceNodeCount == 0 || EA::GetEntityCount(entities) == 0)
        return flatTree;

      bool const canOrigChildrenOverlap = Core::AreChildNodesOverlapping() ||
                                          (EA::GEOMETRY_TYPE == GeometryType::Point && tolerance > TFloatScalar(0)) ||
                                          (EA::GEOMETRY_TYPE == GeometryType::Box && tolerance < TFloatScalar(0));
      flatTree.nodes.reserve(sourceNodeCount + sourceNodeCount / 4 + 1);

      struct LeafPackTask
      {
        CollisionFlatIndex flatNodeIdx;
        NodeValue sourceNode;
        CollisionFlatIndex entityBegin;
        CollisionFlatIndex entityCount;
      };

      struct BfsItem
      {
        CollisionFlatIndex flatIdx;
        NodeValue srcNode;
      };

      std::vector<LeafPackTask> leafPacks;
      leafPacks.reserve(sourceNodeCount);

      std::vector<BfsItem> bfsQueue;
      bfsQueue.reserve(sourceNodeCount);

      flatTree.nodes.emplace_back();
      bfsQueue.push_back({ 0, tree.Core::GetRootNodeValue() });

      CollisionFlatIndex totalEntityCount = 0;

      for (std::size_t qIdx = 0; qIdx < bfsQueue.size(); ++qIdx)
      {
        auto const flatIdx = bfsQueue[qIdx].flatIdx;
        auto const srcNode = bfsQueue[qIdx].srcNode;
        auto const& srcChildren = tree.Core::GetNodeChildren(srcNode);
        auto const& srcEntities = tree.Core::GetNodeEntities(srcNode);

        auto const origChildCount = static_cast<uint32_t>(srcChildren.size());
        auto const ownEntityCount = static_cast<CollisionFlatIndex>(srcEntities.size());

        if (origChildCount == 0)
        {
          if (ownEntityCount > 0)
          {
            auto const eBegin = totalEntityCount;
            totalEntityCount += ownEntityCount;
            flatTree.nodes[flatIdx].dataBegin = eBegin;
            flatTree.nodes[flatIdx].subtreeEntityCount = ownEntityCount;
            leafPacks.push_back({ flatIdx, srcNode, eBegin, ownEntityCount });
          }
        }
        else
        {
          auto const childBegin = static_cast<CollisionFlatIndex>(flatTree.nodes.size());
          bool const hasOwnEntities = ownEntityCount > 0;

          flatTree.nodes[flatIdx].dataBegin = childBegin;
          flatTree.nodes[flatIdx].origChildCount = origChildCount;
          flatTree.nodes[flatIdx].hasOwnChild = hasOwnEntities;
          flatTree.nodes[flatIdx].canChildrenOverlap = canOrigChildrenOverlap;

          for (NodeIDCR childID : srcChildren)
          {
            auto const childFlatIdx = static_cast<CollisionFlatIndex>(flatTree.nodes.size());
            flatTree.nodes.emplace_back();
            bfsQueue.push_back({ childFlatIdx, tree.Core::GetNodeValue(childID) });
          }

          if (hasOwnEntities)
          {
            auto const ownIdx = static_cast<CollisionFlatIndex>(flatTree.nodes.size());
            auto const eBegin = totalEntityCount;
            totalEntityCount += ownEntityCount;

            FlatCollisionNode ownLeaf{};
            ownLeaf.dataBegin = eBegin;
            ownLeaf.subtreeEntityCount = ownEntityCount;
            flatTree.nodes.push_back(ownLeaf);
            leafPacks.push_back({ ownIdx, srcNode, eBegin, ownEntityCount });
          }
        }
      }

      if (totalEntityCount == 0)
        return flatTree;

      if constexpr (std::is_default_constructible_v<CachedCollisionEntity>)
      {
        flatTree.entities.resize(static_cast<std::size_t>(totalEntityCount));

        auto const packLeaf = [&](LeafPackTask const& task) noexcept {
          auto const& srcEntities = tree.Core::GetNodeEntities(task.sourceNode);
          auto leafBox = FloatGA::MakeBoxInverted();
          auto writePos = static_cast<std::size_t>(task.entityBegin);
          for (auto const eid : srcEntities)
          {
            auto const ce = MakeCachedCollisionEntity(entities, eid);
            detail::UniteInBox<FloatGA, GA>(leafBox, GetCachedCollisionGeometry(ce, entities));
            flatTree.entities[writePos++] = ce;
          }
          flatTree.nodes[task.flatNodeIdx].box = leafBox;
        };

        if constexpr (std::is_same_v<TExecMode, ExecutionTags::Parallel>)
        {
          if (totalEntityCount >= COLLISION_PARALLEL_PACK_MIN_ENTITIES && leafPacks.size() >= 8)
          {
            ORTHOTREE_EXEC_POL_DEF(eppack);
            std::for_each(ORTHOTREE_EXEC_POL_ADD(eppack) leafPacks.begin(), leafPacks.end(), packLeaf);
          }
          else
          {
            for (auto const& task : leafPacks)
              packLeaf(task);
          }
        }
        else
        {
          for (auto const& task : leafPacks)
            packLeaf(task);
        }
      }
      else
      {
        flatTree.entities.reserve(static_cast<std::size_t>(totalEntityCount));
        for (auto const& task : leafPacks)
        {
          auto const& srcEntities = tree.Core::GetNodeEntities(task.sourceNode);
          auto leafBox = FloatGA::MakeBoxInverted();
          for (auto const eid : srcEntities)
          {
            auto const ce = MakeCachedCollisionEntity(entities, eid);
            detail::UniteInBox<FloatGA, GA>(leafBox, GetCachedCollisionGeometry(ce, entities));
            flatTree.entities.push_back(ce);
          }
          flatTree.nodes[task.flatNodeIdx].box = leafBox;
        }
      }

      auto const initialNodeCount = flatTree.nodes.size();
      for (auto const& task : leafPacks)
      {
        if (task.entityCount > COLLISION_BUCKET_THRESHOLD)
          SubdivideCollisionLeaf(flatTree, task.flatNodeIdx, entities);
      }

      for (std::size_t i = initialNodeCount; i-- > 0;)
      {
        auto& node = flatTree.nodes[i];
        if (node.IsLeaf())
          continue;

        auto mergedBox = FloatGA::MakeBoxInverted();
        CollisionFlatIndex subCount = 0;
        for (auto const cIdx : node.GetChildIndices())
        {
          auto const& child = flatTree.nodes[cIdx];
          if (child.subtreeEntityCount > 0)
          {
            FloatGA::UniteBoxes(mergedBox, child.box);
            subCount += child.subtreeEntityCount;
          }
        }
        node.box = mergedBox;
        node.subtreeEntityCount = subCount;
      }

      return flatTree;
    }

    template<typename TCollisionDetector>
    static void TestCollisionLeafSelf(
      std::span<CachedCollisionEntity const> slice,
      EntityContainerView entities,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      std::vector<std::pair<EntityID, EntityID>>& out,
      std::size_t iBegin = 0,
      std::size_t iEnd = std::numeric_limits<std::size_t>::max())
    {
      auto const n = slice.size();
      auto const end = std::min(iEnd, n);
      for (std::size_t i = iBegin; i < end; ++i)
      {
        auto const& gA = GetCachedCollisionGeometry(slice[i], entities);
        auto const idA = slice[i].id;
        for (std::size_t j = i + 1; j < n; ++j)
        {
          if (AreEntitiesColliding(gA, GetCachedCollisionGeometry(slice[j], entities), tolerance))
            EmitCollisionPair<true, false>(idA, slice[j].id, detector, out);
        }
      }
    }

    template<typename TItem>
    static constexpr EntityID GetCollisionItemID(TItem const& item) noexcept
    {
      if constexpr (std::is_same_v<TItem, EntityID>)
        return item;
      else
        return item.id;
    }

    template<typename TItem>
    static constexpr decltype(auto) GetCollisionItemGeometry(TItem const& item, EntityContainerView entities) noexcept
    {
      if constexpr (std::is_same_v<TItem, EntityID>)
        return EA::GetGeometry(entities, item);
      else
        return GetCachedCollisionGeometry(item, entities);
    }

    template<typename TItem>
    static constexpr CachedCollisionEntity ToCachedCollisionEntity(TItem const& item, EntityContainerView entities) noexcept
    {
      if constexpr (std::is_same_v<TItem, EntityID>)
        return MakeCachedCollisionEntity(entities, item);
      else
        return item;
    }

    template<bool CANONICALIZE, bool SWAP_OUTPUT, typename TItemA, typename TItemB, typename TCollisionDetector>
    static void TestCollisionLeafCross(
      std::span<TItemA const> sliceA,
      NodeBox const& boxA,
      EntityContainerView entitiesA,
      std::span<TItemB const> sliceB,
      NodeBox const& boxB,
      EntityContainerView entitiesB,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      std::vector<std::pair<EntityID, EntityID>>& out)
    {
      auto const nA = sliceA.size();
      auto const nB = sliceB.size();
      if (nA == 0 || nB == 0)
        return;

      if (nA > nB)
      {
        TestCollisionLeafCross<CANONICALIZE, !SWAP_OUTPUT>(sliceB, boxB, entitiesB, sliceA, boxA, entitiesA, tolerance, detector, out);
        return;
      }

      if (nA > COLLISION_BUCKET_THRESHOLD || nA * nB <= COLLISION_LEAF_CROSS_DIRECT_MAX_PAIRS)
      {
        for (auto const& a : sliceA)
        {
          auto const& gA = GetCollisionItemGeometry(a, entitiesA);
          if (nB > COLLISION_LEAF_BOX_CULL_MIN_ENTITIES && !DoesEntityOverlapBoxForCollision(gA, boxB, tolerance))
            continue;

          auto const idA = GetCollisionItemID(a);
          for (auto const& b : sliceB)
          {
            if (AreEntitiesColliding(gA, GetCollisionItemGeometry(b, entitiesB), tolerance))
              EmitCollisionPair<CANONICALIZE, SWAP_OUTPUT>(idA, GetCollisionItemID(b), detector, out);
          }
        }
        return;
      }

      std::array<std::optional<CachedCollisionEntity>, COLLISION_BUCKET_THRESHOLD> filtA;
      std::size_t countA = 0;
      auto tightA = FloatGA::MakeBoxInverted();

      for (auto const& a : sliceA)
      {
        auto const& gA = GetCollisionItemGeometry(a, entitiesA);
        if (DoesEntityOverlapBoxForCollision(gA, boxB, tolerance))
        {
          filtA[countA++].emplace(ToCachedCollisionEntity(a, entitiesA));
          detail::UniteInBox<FloatGA, GA>(tightA, gA);
        }
      }

      if (countA == 0)
        return;

      if (countA == 1)
      {
        auto const& gA = GetCachedCollisionGeometry(*filtA[0], entitiesA);
        auto const idA = filtA[0]->id;
        for (auto const& b : sliceB)
        {
          if (AreEntitiesColliding(gA, GetCollisionItemGeometry(b, entitiesB), tolerance))
            EmitCollisionPair<CANONICALIZE, SWAP_OUTPUT>(idA, GetCollisionItemID(b), detector, out);
        }
        return;
      }

      for (auto const& b : sliceB)
      {
        auto const& gB = GetCollisionItemGeometry(b, entitiesB);
        if (!DoesEntityOverlapBoxForCollision(gB, tightA, tolerance))
          continue;

        auto const idB = GetCollisionItemID(b);
        for (std::size_t i = 0; i < countA; ++i)
        {
          if (AreEntitiesColliding(GetCachedCollisionGeometry(*filtA[i], entitiesA), gB, tolerance))
            EmitCollisionPair<CANONICALIZE, SWAP_OUTPUT>(filtA[i]->id, idB, detector, out);
        }
      }
    }

    template<bool CANONICALIZE, bool SWAP_OUTPUT, typename TCollisionDetector>
    static void CollidePairFlat(
      FlatCollisionTree const& treeA,
      EntityContainerView entitiesA,
      FlatCollisionTree const& treeB,
      EntityContainerView entitiesB,
      CollisionFlatIndex rootA,
      CollisionFlatIndex rootB,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      std::vector<CollisionPairFrame>& pairStack,
      std::vector<std::pair<EntityID, EntityID>>& out)
    {
      auto const& startA = treeA.nodes[rootA];
      auto const& startB = treeB.nodes[rootB];
      if (startA.subtreeEntityCount == 0 || startB.subtreeEntityCount == 0 || !AreNodeBoxesOverlappingForCollision(startA.box, startB.box, tolerance))
        return;

      auto const stackBase = pairStack.size();
      pairStack.push_back({ rootA, rootB });

      while (pairStack.size() > stackBase)
      {
        auto const [idxA, idxB] = pairStack.back();
        pairStack.pop_back();

        auto const& nodeA = treeA.nodes[idxA];
        auto const& nodeB = treeB.nodes[idxB];
        bool const leafA = nodeA.IsLeaf();
        bool const leafB = nodeB.IsLeaf();

        if (leafA && leafB)
        {
          TestCollisionLeafCross<CANONICALIZE, SWAP_OUTPUT>(
            treeA.GetSlice(nodeA), nodeA.box, entitiesA, treeB.GetSlice(nodeB), nodeB.box, entitiesB, tolerance, detector, out);
        }
        else if (!leafA && (leafB || ShouldSplitCollisionA(nodeA, nodeB)))
        {
          for (auto const cIdx : nodeA.GetChildIndices())
          {
            auto const& childA = treeA.nodes[cIdx];
            if (childA.subtreeEntityCount > 0 && AreNodeBoxesOverlappingForCollision(childA.box, nodeB.box, tolerance))
              pairStack.push_back({ cIdx, idxB });
          }
        }
        else
        {
          for (auto const cIdx : nodeB.GetChildIndices())
          {
            auto const& childB = treeB.nodes[cIdx];
            if (childB.subtreeEntityCount > 0 && AreNodeBoxesOverlappingForCollision(nodeA.box, childB.box, tolerance))
              pairStack.push_back({ idxA, cIdx });
          }
        }
      }
    }

    template<typename TCollisionDetector>
    static void CollideSelfFlat(
      FlatCollisionTree const& tree,
      EntityContainerView entities,
      CollisionFlatIndex rootIdx,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      std::vector<CollisionFlatIndex>& selfStack,
      std::vector<CollisionPairFrame>& pairStack,
      std::vector<std::pair<EntityID, EntityID>>& out)
    {
      auto const stackBase = selfStack.size();
      selfStack.push_back(rootIdx);

      while (selfStack.size() > stackBase)
      {
        auto const idx = selfStack.back();
        selfStack.pop_back();

        auto const& node = tree.nodes[idx];
        if (node.subtreeEntityCount <= 1)
          continue;

        if (node.IsLeaf())
        {
          TestCollisionLeafSelf(tree.GetSlice(node), entities, tolerance, detector, out);
          continue;
        }

        if (node.hasOwnChild)
        {
          auto const ownIdx = node.GetOwnChildIndex();
          auto const& ownNode = tree.nodes[ownIdx];
          if (ownNode.subtreeEntityCount > 0)
          {
            for (auto const cIdx : node.GetOrigChildIndices())
            {
              auto const& cNode = tree.nodes[cIdx];
              if (cNode.subtreeEntityCount > 0 && AreNodeBoxesOverlappingForCollision(ownNode.box, cNode.box, tolerance))
                CollidePairFlat<true, false>(tree, entities, tree, entities, ownIdx, cIdx, tolerance, detector, pairStack, out);
            }
          }
        }

        if (node.canChildrenOverlap)
        {
          for (uint32_t i = 0; i < node.origChildCount; ++i)
          {
            auto const c1 = node.GetChildIndex(i);
            auto const& n1 = tree.nodes[c1];
            if (n1.subtreeEntityCount == 0)
              continue;

            for (uint32_t j = i + 1; j < node.origChildCount; ++j)
            {
              auto const c2 = node.GetChildIndex(j);
              auto const& n2 = tree.nodes[c2];
              if (n2.subtreeEntityCount > 0 && AreNodeBoxesOverlappingForCollision(n1.box, n2.box, tolerance))
                CollidePairFlat<true, false>(tree, entities, tree, entities, c1, c2, tolerance, detector, pairStack, out);
            }
          }
        }

        for (auto const cIdx : node.GetChildIndices())
        {
          if (tree.nodes[cIdx].subtreeEntityCount > 1)
            selfStack.push_back(cIdx);
        }
      }
    }

    template<bool SWAP_OUTPUT, typename TCollisionDetector>
    static void CollideFlatVsOriginal(
      LazyCollisionCache const& flatCache,
      CollisionFlatIndex rootFlatIdx,
      EntityContainerView flatEntities,
      OrthoTreeQueryBase const& origTree,
      LazyCollisionCache& origCache,
      NodeValue rootOrigNode,
      NodeBox const& rootOrigBox,
      EntityContainerView origEntities,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      std::vector<CollisionFlatOrigFrame>& flatOrigStack,
      std::vector<CollisionPairFrame>& pairStack,
      std::vector<std::pair<EntityID, EntityID>>& out)
    {
      auto const& startFlat = flatCache.flat.nodes[rootFlatIdx];
      if (startFlat.subtreeEntityCount == 0 || !AreNodeBoxesOverlappingForCollision(startFlat.box, rootOrigBox, tolerance))
        return;

      auto const stackBase = flatOrigStack.size();
      flatOrigStack.push_back({ rootFlatIdx, rootOrigNode, rootOrigBox });

      auto const shouldDirectLeafTest = [](std::size_t nA, std::size_t nB) noexcept {
        auto const maxLeaf = std::max(nA, nB);
        return maxLeaf <= COLLISION_BUCKET_THRESHOLD ||
               (std::min(nA, nB) <= COLLISION_BUCKET_THRESHOLD && maxLeaf <= COLLISION_FAT_LEAF_CACHE_THRESHOLD);
      };

      while (flatOrigStack.size() > stackBase)
      {
        auto const [fIdx, oNode, oBox] = flatOrigStack.back();
        flatOrigStack.pop_back();

        auto const& fNode = flatCache.flat.nodes[fIdx];
        auto const& oChildren = origTree.Core::GetNodeChildren(oNode);
        bool const fLeaf = fNode.IsLeaf();
        bool const oLeaf = oChildren.empty();

        if (fLeaf && oLeaf)
        {
          auto const& oEntities = origTree.Core::GetNodeEntities(oNode);
          if (!oEntities.empty())
          {
            if (shouldDirectLeafTest(static_cast<std::size_t>(fNode.EntityCount()), oEntities.size()))
            {
              TestCollisionLeafCross<false, SWAP_OUTPUT>(
                flatCache.flat.GetSlice(fNode),
                fNode.box,
                flatEntities,
                std::span<EntityID const>(oEntities.data(), oEntities.size()),
                oBox,
                origEntities,
                tolerance,
                detector,
                out);
            }
            else
            {
              auto const oFlatIdx = origCache.GetOrBuild(origTree, oNode, origEntities);
              CollidePairFlat<false, SWAP_OUTPUT>(
                flatCache.flat, flatEntities, origCache.flat, origEntities, fIdx, oFlatIdx, tolerance, detector, pairStack, out);
            }
          }
        }
        else if (!fLeaf && (oLeaf || FloatGA::GetBoxExtentSum(fNode.box) >= FloatGA::GetBoxExtentSum(oBox)))
        {
          for (auto const cIdx : fNode.GetChildIndices())
          {
            auto const& childF = flatCache.flat.nodes[cIdx];
            if (childF.subtreeEntityCount > 0 && AreNodeBoxesOverlappingForCollision(childF.box, oBox, tolerance))
              flatOrigStack.push_back({ cIdx, oNode, oBox });
          }
        }
        else
        {
          auto const& oEntities = origTree.Core::GetNodeEntities(oNode);
          if (!oEntities.empty())
          {
            if (fLeaf && shouldDirectLeafTest(static_cast<std::size_t>(fNode.EntityCount()), oEntities.size()))
            {
              TestCollisionLeafCross<false, SWAP_OUTPUT>(
                flatCache.flat.GetSlice(fNode),
                fNode.box,
                flatEntities,
                std::span<EntityID const>(oEntities.data(), oEntities.size()),
                oBox,
                origEntities,
                tolerance,
                detector,
                out);
            }
            else
            {
              auto const oFlatIdx = origCache.GetOrBuild(origTree, oNode, origEntities);
              CollidePairFlat<false, SWAP_OUTPUT>(
                flatCache.flat, flatEntities, origCache.flat, origEntities, fIdx, oFlatIdx, tolerance, detector, pairStack, out);
            }
          }

          for (NodeIDCR childID : oChildren)
          {
            auto const childVal = origTree.Core::GetNodeValue(childID);
            auto const childBox = GetCollisionNodeBoxSafe(origTree, childVal);
            if (AreNodeBoxesOverlappingForCollision(fNode.box, childBox, tolerance))
              flatOrigStack.push_back({ fIdx, childVal, childBox });
          }
        }
      }
    }

    template<typename TCollisionDetector>
    static std::vector<std::pair<EntityID, EntityID>> CollideCrossLazy(
      OrthoTreeQueryBase const& leftTree,
      EntityContainerView leftEntities,
      NodeValue rootL,
      NodeBox const& rootBoxL,
      std::size_t leftEntityCount,
      OrthoTreeQueryBase const& rightTree,
      EntityContainerView rightEntities,
      NodeValue rootR,
      NodeBox const& rootBoxR,
      std::size_t rightEntityCount,
      TFloatScalar tolerance,
      TCollisionDetector const& detector)
    {
      std::vector<std::pair<EntityID, EntityID>> collidedEntities;
      collidedEntities.reserve(std::max<std::size_t>(64, std::min(leftEntityCount, rightEntityCount) / 10));

      LazyCollisionCache cacheL;
      LazyCollisionCache cacheR;

      struct OrigPairFrame
      {
        NodeValue nodeL;
        NodeBox boxL;
        NodeValue nodeR;
        NodeBox boxR;
      };

      std::vector<OrigPairFrame> stack;
      stack.reserve(128);
      stack.push_back({ rootL, rootBoxL, rootR, rootBoxR });

      std::vector<CollisionFlatOrigFrame> flatOrigStack;
      flatOrigStack.reserve(64);

      std::vector<CollisionPairFrame> pairStack;
      pairStack.reserve(128);

      while (!stack.empty())
      {
        auto const [nodeL, boxL, nodeR, boxR] = stack.back();
        stack.pop_back();

        auto const& childrenL = leftTree.Core::GetNodeChildren(nodeL);
        auto const& childrenR = rightTree.Core::GetNodeChildren(nodeR);
        bool const leafL = childrenL.empty();
        bool const leafR = childrenR.empty();

        if (leafL && leafR)
        {
          auto const& eL = leftTree.Core::GetNodeEntities(nodeL);
          auto const& eR = rightTree.Core::GetNodeEntities(nodeR);
          if (!eL.empty() && !eR.empty())
          {
            auto const maxLeaf = std::max(eL.size(), eR.size());
            if (maxLeaf <= COLLISION_BUCKET_THRESHOLD || (std::min(eL.size(), eR.size()) <= COLLISION_BUCKET_THRESHOLD && maxLeaf <= COLLISION_FAT_LEAF_CACHE_THRESHOLD))
            {
              TestCollisionLeafCross<false, false>(
                std::span<EntityID const>(eL.data(), eL.size()),
                boxL,
                leftEntities,
                std::span<EntityID const>(eR.data(), eR.size()),
                boxR,
                rightEntities,
                tolerance,
                detector,
                collidedEntities);
            }
            else
            {
              auto const flatL = cacheL.GetOrBuild(leftTree, nodeL, leftEntities);
              auto const flatR = cacheR.GetOrBuild(rightTree, nodeR, rightEntities);
              CollidePairFlat<false, false>(
                cacheL.flat, leftEntities, cacheR.flat, rightEntities, flatL, flatR, tolerance, detector, pairStack, collidedEntities);
            }
          }
        }
        else if (!leafL && (leafR || FloatGA::GetBoxExtentSum(boxL) >= FloatGA::GetBoxExtentSum(boxR)))
        {
          if (!leftTree.Core::IsNodeEntitiesEmpty(nodeL))
          {
            auto const flatL = cacheL.GetOrBuild(leftTree, nodeL, leftEntities);
            CollideFlatVsOriginal<false>(
              cacheL, flatL, leftEntities, rightTree, cacheR, nodeR, boxR, rightEntities, tolerance, detector, flatOrigStack, pairStack, collidedEntities);
          }

          for (NodeIDCR childID : childrenL)
          {
            auto const childVal = leftTree.Core::GetNodeValue(childID);
            auto const childBox = GetCollisionNodeBoxSafe(leftTree, childVal);
            if (AreNodeBoxesOverlappingForCollision(childBox, boxR, tolerance))
              stack.push_back({ childVal, childBox, nodeR, boxR });
          }
        }
        else
        {
          if (!rightTree.Core::IsNodeEntitiesEmpty(nodeR))
          {
            auto const flatR = cacheR.GetOrBuild(rightTree, nodeR, rightEntities);
            CollideFlatVsOriginal<true>(
              cacheR, flatR, rightEntities, leftTree, cacheL, nodeL, boxL, leftEntities, tolerance, detector, flatOrigStack, pairStack, collidedEntities);
          }

          for (NodeIDCR childID : childrenR)
          {
            auto const childVal = rightTree.Core::GetNodeValue(childID);
            auto const childBox = GetCollisionNodeBoxSafe(rightTree, childVal);
            if (AreNodeBoxesOverlappingForCollision(boxL, childBox, tolerance))
              stack.push_back({ nodeL, boxL, childVal, childBox });
          }
        }
      }

      return collidedEntities;
    }

    template<typename TExecMode, typename TWorkExecutor>
    static std::vector<std::pair<EntityID, EntityID>> ExecuteCollisionTasksParallel(
      std::vector<CollisionWorkItem> const& readyTasks, TWorkExecutor const& executeWorkItem, [[maybe_unused]] TExecMode execMode)
    {
      std::vector<std::pair<EntityID, EntityID>> collidedEntities;
      if (readyTasks.empty())
        return collidedEntities;

      if (readyTasks.size() == 1)
      {
        executeWorkItem(readyTasks[0], collidedEntities);
        return collidedEntities;
      }

      struct TaskState
      {
        CollisionWorkItem work;
        std::vector<std::pair<EntityID, EntityID>> hits;
      };

      std::vector<TaskState> tasks(readyTasks.size());
      for (std::size_t i = 0; i < readyTasks.size(); ++i)
        tasks[i].work = readyTasks[i];

      ORTHOTREE_EXEC_POL_PAR_DEF(epcd);
      std::for_each(ORTHOTREE_EXEC_POL_ADD(epcd) tasks.begin(), tasks.end(), [&](TaskState& task) { executeWorkItem(task.work, task.hits); });

      std::size_t totalHits = 0;
      for (auto const& task : tasks)
        totalHits += task.hits.size();

      collidedEntities.reserve(totalHits);
      for (auto const& task : tasks)
        collidedEntities.insert(collidedEntities.end(), task.hits.begin(), task.hits.end());

      return collidedEntities;
    }

    static std::vector<CollisionWorkItem> BuildCollisionFrontier(
      FlatCollisionTree const& treeA, FlatCollisionTree const& treeB, bool isSelfMode, TFloatScalar tolerance, std::size_t targetTasks)
    {
      std::priority_queue<CollisionWorkItem> splittable;
      std::vector<CollisionWorkItem> readyTasks;
      readyTasks.reserve(targetTasks * 2);

      constexpr uint64_t LEAF_CROSS_CHUNK_MIN_WORK =
        static_cast<uint64_t>(COLLISION_LARGE_LEAF_CHUNK_SIZE) * static_cast<uint64_t>(COLLISION_LARGE_LEAF_CHUNK_SIZE);

      auto const enqueueSelf = [&](CollisionFlatIndex idx) {
        auto const& n = treeA.nodes[idx];
        if (n.subtreeEntityCount <= 1)
          return;

        auto const cnt = static_cast<uint64_t>(n.subtreeEntityCount);
        if (n.IsLeaf())
        {
          auto const w = cnt * (cnt - 1) / 2;
          if (n.EntityCount() < COLLISION_LARGE_LEAF_CHUNK_SIZE * 2)
            readyTasks.push_back({ CollisionWorkKind::SelfNode, idx, 0, 0, 0, w });
          else
            splittable.push({ CollisionWorkKind::SelfNode, idx, 0, 0, 0, w });
        }
        else
        {
          auto const logFactor = std::max<uint64_t>(1, static_cast<uint64_t>(std::bit_width(cnt)));
          auto const w = cnt * logFactor;
          splittable.push({ CollisionWorkKind::SelfNode, idx, 0, 0, 0, w });
        }
      };

      auto const enqueuePair = [&](CollisionFlatIndex idxA, CollisionFlatIndex idxB) {
        auto const& nA = treeA.nodes[idxA];
        auto const& nB = treeB.nodes[idxB];
        if (nA.subtreeEntityCount == 0 || nB.subtreeEntityCount == 0 || !AreNodeBoxesOverlappingForCollision(nA.box, nB.box, tolerance))
          return;

        auto const w = static_cast<uint64_t>(nA.subtreeEntityCount) * static_cast<uint64_t>(nB.subtreeEntityCount);
        if (nA.IsLeaf() && nB.IsLeaf() && (w < LEAF_CROSS_CHUNK_MIN_WORK || std::max(nA.EntityCount(), nB.EntityCount()) < 2))
          readyTasks.push_back({ CollisionWorkKind::PairNodes, idxA, idxB, 0, 0, w });
        else
          splittable.push({ CollisionWorkKind::PairNodes, idxA, idxB, 0, 0, w });
      };

      if (isSelfMode)
        enqueueSelf(0);
      else
        enqueuePair(0, 0);

      while (!splittable.empty() && (splittable.size() + readyTasks.size()) < targetTasks)
      {
        auto const item = splittable.top();
        splittable.pop();

        if (item.kind == CollisionWorkKind::SelfNode)
        {
          auto const& node = treeA.nodes[item.idxA];
          if (node.IsLeaf())
          {
            auto const n = node.EntityCount();
            auto const numChunks = std::max<std::size_t>(
              2,
              std::min<std::size_t>(targetTasks, (static_cast<std::size_t>(n) + COLLISION_LARGE_LEAF_CHUNK_SIZE - 1) / COLLISION_LARGE_LEAF_CHUNK_SIZE));
            CollisionFlatIndex b = 0;
            for (std::size_t k = 0; k < numChunks && b < n; ++k)
            {
              CollisionFlatIndex e = n;
              if (k + 1 < numChunks)
              {
                auto const remFrac = static_cast<double>(numChunks - 1 - k) / static_cast<double>(numChunks);
                auto const approxEnd = static_cast<std::size_t>(std::llround(static_cast<double>(n) * (1.0 - std::sqrt(remFrac))));
                e = static_cast<CollisionFlatIndex>(std::clamp<std::size_t>(approxEnd, static_cast<std::size_t>(b) + 1, static_cast<std::size_t>(n)));
              }
              auto const rows = static_cast<uint64_t>(e - b);
              auto const w = rows * (static_cast<uint64_t>(n) - 1 - static_cast<uint64_t>(b)) - rows * (rows - 1) / 2;
              readyTasks.push_back({ CollisionWorkKind::LeafSelfChunk, item.idxA, 0, b, e, w });
              b = e;
            }
          }
          else
          {
            for (auto const cIdx : node.GetChildIndices())
              enqueueSelf(cIdx);

            if (node.hasOwnChild)
            {
              auto const ownIdx = node.GetOwnChildIndex();
              for (auto const cIdx : node.GetOrigChildIndices())
                enqueuePair(ownIdx, cIdx);
            }

            if (node.canChildrenOverlap)
            {
              for (uint32_t i = 0; i < node.origChildCount; ++i)
                for (uint32_t j = i + 1; j < node.origChildCount; ++j)
                  enqueuePair(node.GetChildIndex(i), node.GetChildIndex(j));
            }
          }
        }
        else
        {
          auto const& nodeA = treeA.nodes[item.idxA];
          auto const& nodeB = treeB.nodes[item.idxB];
          bool const leafA = nodeA.IsLeaf();
          bool const leafB = nodeB.IsLeaf();

          if (leafA && leafB)
          {
            auto const nA = nodeA.EntityCount();
            auto const nB = nodeB.EntityCount();
            bool const chunkA = (nA >= nB);
            auto const bigN = chunkA ? nA : nB;
            auto const smallN = chunkA ? nB : nA;
            auto const kind = chunkA ? CollisionWorkKind::LeafCrossChunkA : CollisionWorkKind::LeafCrossChunkB;
            auto const numChunks = std::max<std::size_t>(
              2,
              std::min<std::size_t>(targetTasks, (static_cast<std::size_t>(bigN) + COLLISION_LARGE_LEAF_CHUNK_SIZE - 1) / COLLISION_LARGE_LEAF_CHUNK_SIZE));
            auto const stride = static_cast<CollisionFlatIndex>((static_cast<std::size_t>(bigN) + numChunks - 1) / numChunks);
            for (CollisionFlatIndex b = 0; b < bigN;)
            {
              auto const e = (bigN - b <= stride) ? bigN : static_cast<CollisionFlatIndex>(b + stride);
              auto const w = static_cast<uint64_t>(e - b) * static_cast<uint64_t>(smallN);
              readyTasks.push_back({ kind, item.idxA, item.idxB, b, e, w });
              b = e;
            }
          }
          else if (!leafA && (leafB || ShouldSplitCollisionA(nodeA, nodeB)))
          {
            for (auto const cIdx : nodeA.GetChildIndices())
              enqueuePair(cIdx, item.idxB);
          }
          else
          {
            for (auto const cIdx : nodeB.GetChildIndices())
              enqueuePair(item.idxA, cIdx);
          }
        }
      }

      while (!splittable.empty())
      {
        readyTasks.push_back(splittable.top());
        splittable.pop();
      }

      std::stable_sort(readyTasks.begin(), readyTasks.end(), [](CollisionWorkItem const& a, CollisionWorkItem const& b) noexcept {
        return a.weight > b.weight;
      });

      return readyTasks;
    }

    template<typename TExecMode, typename TCollisionDetector>
    static std::vector<std::pair<EntityID, EntityID>> CollideSelfImpl(
      OrthoTreeQueryBase const& tree, EntityContainerView entities, TFloatScalar tolerance, TCollisionDetector const& detector, [[maybe_unused]] TExecMode execMode)
    {
      if (tree.Core::GetNodeCount() == 0 || EA::GetEntityCount(entities) <= 1)
        return {};

      auto const flatTree = BuildFlatCollisionTree(tree, entities, tolerance, execMode);
      if (flatTree.nodes.empty() || flatTree.nodes[0].subtreeEntityCount <= 1)
        return {};

      if constexpr (std::is_same_v<TExecMode, ExecutionTags::Parallel>)
      {
        auto const hwThreads = detail::GetParallelWorkerCount();
        if (hwThreads > 1 && flatTree.nodes[0].subtreeEntityCount >= COLLISION_PARALLEL_MIN_ENTITIES)
        {
          auto const targetTasks = std::max<std::size_t>(16, static_cast<std::size_t>(hwThreads) * 8);
          auto const readyTasks = BuildCollisionFrontier(flatTree, flatTree, true, tolerance, targetTasks);
          return ExecuteCollisionTasksParallel(
            readyTasks,
            [&](CollisionWorkItem const& w, std::vector<std::pair<EntityID, EntityID>>& hits) {
              if (w.kind == CollisionWorkKind::LeafSelfChunk)
              {
                TestCollisionLeafSelf(
                  flatTree.GetSlice(flatTree.nodes[w.idxA]),
                  entities,
                  tolerance,
                  detector,
                  hits,
                  static_cast<std::size_t>(w.chunkBegin),
                  static_cast<std::size_t>(w.chunkEnd));
              }
              else if (w.kind == CollisionWorkKind::LeafCrossChunkA)
              {
                auto const& nodeA = flatTree.nodes[w.idxA];
                auto const& nodeB = flatTree.nodes[w.idxB];
                TestCollisionLeafCross<true, false>(
                  flatTree.GetSlice(nodeA).subspan(static_cast<std::size_t>(w.chunkBegin), static_cast<std::size_t>(w.chunkEnd - w.chunkBegin)),
                  nodeA.box,
                  entities,
                  flatTree.GetSlice(nodeB),
                  nodeB.box,
                  entities,
                  tolerance,
                  detector,
                  hits);
              }
              else if (w.kind == CollisionWorkKind::LeafCrossChunkB)
              {
                auto const& nodeA = flatTree.nodes[w.idxA];
                auto const& nodeB = flatTree.nodes[w.idxB];
                TestCollisionLeafCross<true, false>(
                  flatTree.GetSlice(nodeA),
                  nodeA.box,
                  entities,
                  flatTree.GetSlice(nodeB).subspan(static_cast<std::size_t>(w.chunkBegin), static_cast<std::size_t>(w.chunkEnd - w.chunkBegin)),
                  nodeB.box,
                  entities,
                  tolerance,
                  detector,
                  hits);
              }
              else if (w.kind == CollisionWorkKind::SelfNode)
              {
                std::vector<CollisionFlatIndex> selfStack;
                selfStack.reserve(64);
                std::vector<CollisionPairFrame> pairStack;
                pairStack.reserve(64);
                CollideSelfFlat(flatTree, entities, w.idxA, tolerance, detector, selfStack, pairStack, hits);
              }
              else
              {
                std::vector<CollisionPairFrame> pairStack;
                pairStack.reserve(64);
                CollidePairFlat<true, false>(flatTree, entities, flatTree, entities, w.idxA, w.idxB, tolerance, detector, pairStack, hits);
              }
            },
            execMode);
        }
      }

      std::vector<std::pair<EntityID, EntityID>> collidedEntities;
      collidedEntities.reserve(std::max<std::size_t>(64, static_cast<std::size_t>(flatTree.nodes[0].subtreeEntityCount) / 10));
      std::vector<CollisionFlatIndex> selfStack;
      selfStack.reserve(128);
      std::vector<CollisionPairFrame> pairStack;
      pairStack.reserve(128);
      CollideSelfFlat(flatTree, entities, 0, tolerance, detector, selfStack, pairStack, collidedEntities);
      return collidedEntities;
    }

    template<typename TExecMode, typename TCollisionDetector>
    static std::vector<std::pair<EntityID, EntityID>> CollideCrossImpl(
      OrthoTreeQueryBase const& leftTree,
      EntityContainerView leftEntities,
      OrthoTreeQueryBase const& rightTree,
      EntityContainerView rightEntities,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      [[maybe_unused]] TExecMode execMode)
    {
      auto const leftEntityCount = EA::GetEntityCount(leftEntities);
      auto const rightEntityCount = EA::GetEntityCount(rightEntities);
      if (leftTree.Core::GetNodeCount() == 0 || rightTree.Core::GetNodeCount() == 0 || leftEntityCount == 0 || rightEntityCount == 0)
        return {};

      auto const rootL = leftTree.Core::GetRootNodeValue();
      auto const rootR = rightTree.Core::GetRootNodeValue();
      auto const rootBoxL = GetCollisionRootBoxSafe(leftTree, rootL, leftEntities);
      auto const rootBoxR = GetCollisionRootBoxSafe(rightTree, rootR, rightEntities);
      if (!AreNodeBoxesOverlappingForCollision(rootBoxL, rootBoxR, tolerance))
        return {};

      if constexpr (std::is_same_v<TExecMode, ExecutionTags::Parallel>)
      {
        auto const hwThreads = detail::GetParallelWorkerCount();
        if (hwThreads > 1 && std::min(leftEntityCount, rightEntityCount) >= COLLISION_PARALLEL_MIN_ENTITIES / 2)
        {
          // Quick overlap probe so sparse/tiny-overlap trees stay lazy instead of flattening both full trees
          struct ProbeFrame
          {
            NodeValue nodeL;
            NodeBox boxL;
            NodeValue nodeR;
            NodeBox boxR;
          };
          std::queue<ProbeFrame> probeQ;
          probeQ.push({ rootL, rootBoxL, rootR, rootBoxR });
          std::size_t leafHits = 0;
          std::size_t steps = 0;
          bool hasFatNodeOverlap = false;
          auto const minParallelFrontier = std::clamp<std::size_t>(static_cast<std::size_t>(hwThreads), 2, 16);
          auto const maxProbeSteps = std::max<std::size_t>(24, minParallelFrontier * 3);
          while (!probeQ.empty() && probeQ.size() < minParallelFrontier * 2 && steps < maxProbeSteps)
          {
            auto const cur = probeQ.front();
            probeQ.pop();
            ++steps;

            if (leftTree.Core::GetNodeEntities(cur.nodeL).size() > COLLISION_FAT_LEAF_CACHE_THRESHOLD || rightTree.Core::GetNodeEntities(cur.nodeR).size() > COLLISION_FAT_LEAF_CACHE_THRESHOLD)
            {
              hasFatNodeOverlap = true;
              break;
            }

            auto const& chL = leftTree.Core::GetNodeChildren(cur.nodeL);
            auto const& chR = rightTree.Core::GetNodeChildren(cur.nodeR);
            bool const lLeaf = chL.empty();
            bool const rLeaf = chR.empty();
            if (lLeaf && rLeaf)
            {
              ++leafHits;
              continue;
            }
            if (!lLeaf && (rLeaf || FloatGA::GetBoxExtentSum(cur.boxL) >= FloatGA::GetBoxExtentSum(cur.boxR)))
            {
              for (NodeIDCR cid : chL)
              {
                auto const cv = leftTree.Core::GetNodeValue(cid);
                auto const cb = GetCollisionNodeBoxSafe(leftTree, cv);
                if (AreNodeBoxesOverlappingForCollision(cb, cur.boxR, tolerance))
                  probeQ.push({ cv, cb, cur.nodeR, cur.boxR });
              }
            }
            else
            {
              for (NodeIDCR cid : chR)
              {
                auto const cv = rightTree.Core::GetNodeValue(cid);
                auto const cb = GetCollisionNodeBoxSafe(rightTree, cv);
                if (AreNodeBoxesOverlappingForCollision(cur.boxL, cb, tolerance))
                  probeQ.push({ cur.nodeL, cur.boxL, cv, cb });
              }
            }
          }

          if (hasFatNodeOverlap || probeQ.size() + leafHits >= minParallelFrontier)
          {
            auto const flatL = BuildFlatCollisionTree(leftTree, leftEntities, tolerance, execMode);
            auto const flatR = BuildFlatCollisionTree(rightTree, rightEntities, tolerance, execMode);
            if (flatL.nodes.empty() || flatR.nodes.empty() || flatL.nodes[0].subtreeEntityCount == 0 || flatR.nodes[0].subtreeEntityCount == 0)
              return {};
            if (!AreNodeBoxesOverlappingForCollision(flatL.nodes[0].box, flatR.nodes[0].box, tolerance))
              return {};

            auto const targetTasks = std::max<std::size_t>(16, static_cast<std::size_t>(hwThreads) * 8);
            auto const readyTasks = BuildCollisionFrontier(flatL, flatR, false, tolerance, targetTasks);
            return ExecuteCollisionTasksParallel(
              readyTasks,
              [&](CollisionWorkItem const& w, std::vector<std::pair<EntityID, EntityID>>& hits) {
                if (w.kind == CollisionWorkKind::LeafCrossChunkA)
                {
                  auto const& nodeA = flatL.nodes[w.idxA];
                  auto const& nodeB = flatR.nodes[w.idxB];
                  TestCollisionLeafCross<false, false>(
                    flatL.GetSlice(nodeA).subspan(static_cast<std::size_t>(w.chunkBegin), static_cast<std::size_t>(w.chunkEnd - w.chunkBegin)),
                    nodeA.box,
                    leftEntities,
                    flatR.GetSlice(nodeB),
                    nodeB.box,
                    rightEntities,
                    tolerance,
                    detector,
                    hits);
                }
                else if (w.kind == CollisionWorkKind::LeafCrossChunkB)
                {
                  auto const& nodeA = flatL.nodes[w.idxA];
                  auto const& nodeB = flatR.nodes[w.idxB];
                  TestCollisionLeafCross<false, false>(
                    flatL.GetSlice(nodeA),
                    nodeA.box,
                    leftEntities,
                    flatR.GetSlice(nodeB).subspan(static_cast<std::size_t>(w.chunkBegin), static_cast<std::size_t>(w.chunkEnd - w.chunkBegin)),
                    nodeB.box,
                    rightEntities,
                    tolerance,
                    detector,
                    hits);
                }
                else
                {
                  std::vector<CollisionPairFrame> pairStack;
                  pairStack.reserve(64);
                  CollidePairFlat<false, false>(flatL, leftEntities, flatR, rightEntities, w.idxA, w.idxB, tolerance, detector, pairStack, hits);
                }
              },
              execMode);
          }
        }
      }

      return CollideCrossLazy(
        leftTree, leftEntities, rootL, rootBoxL, leftEntityCount, rightTree, rightEntities, rootR, rootBoxR, rightEntityCount, tolerance, detector);
    }

  public:
    // Collision detection: Returns all overlapping entities from the source trees.
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::optional<FCollisionDetector>>
      requires(IS_EXEC_MODE_V<TExecMode> && IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    static std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      OrthoTreeQueryBase const& leftTree,
      EntityContainerView leftEntities,
      OrthoTreeQueryBase const& rightTree,
      EntityContainerView rightEntities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TCollisionDetector const& collisionDetector = std::nullopt,
      TExecMode execMode = {})
    {
      return DispatchCollisionDetector(collisionDetector, [&](auto const& unwrappedDetector) {
        return CollideCrossImpl(leftTree, leftEntities, rightTree, rightEntities, tolerance, unwrappedDetector, execMode);
      });
    }

    // Collision detection between source trees with explicit execution mode
    template<typename TExecMode>
      requires(IS_EXEC_MODE_V<TExecMode>)
    static std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      OrthoTreeQueryBase const& leftTree,
      EntityContainerView leftEntities,
      OrthoTreeQueryBase const& rightTree,
      EntityContainerView rightEntities,
      TFloatScalar tolerance,
      TExecMode execMode)
    {
      return CollideCrossImpl(leftTree, leftEntities, rightTree, rightEntities, tolerance, std::monostate{}, execMode);
    }

    // Collision detection: Returns all overlapping entities from the source trees.
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::optional<FCollisionDetector>>
      requires(IS_EXEC_MODE_V<TExecMode> && IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      EntityContainerView const& boxes,
      OrthoTreeQueryBase const& otherTree,
      EntityContainerView const& otherBoxes,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TCollisionDetector const& collisionDetector = std::nullopt,
      TExecMode execMode = {}) const
    {
      return CollisionDetection<TExecMode>(*this, boxes, otherTree, otherBoxes, tolerance, collisionDetector, execMode);
    }

    // Collision detection with another tree with explicit execution mode
    template<typename TExecMode>
      requires(IS_EXEC_MODE_V<TExecMode>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      EntityContainerView const& boxes, OrthoTreeQueryBase const& otherTree, EntityContainerView const& otherBoxes, TFloatScalar tolerance, TExecMode execMode) const
    {
      return CollisionDetection<TExecMode>(*this, boxes, otherTree, otherBoxes, tolerance, std::monostate{}, execMode);
    }

  private:
    // Collision detection between the stored entities
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::monostate>
    std::vector<std::pair<EntityID, EntityID>> CollectCollidedEntities(
      EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TCollisionDetector const& collisionDetector = {}, TExecMode execMode = {}) const
    {
      static_assert(IS_EXEC_MODE_V<TExecMode>, "Invalid execution tag!");
      return DispatchCollisionDetector(collisionDetector, [&](auto const& unwrappedDetector) {
        return CollideSelfImpl(*this, entities, tolerance, unwrappedDetector, execMode);
      });
    }

  public:
    // Collision detection between the stored entities
    template<typename TExecMode = SeqExec>
      requires(IS_EXEC_MODE_V<TExecMode>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TExecMode execMode = {}) const
    {
      return CollectCollidedEntities(entities, tolerance, std::monostate{}, execMode);
    }

    // Collision detection between the stored entities with custom collision detector
    template<typename TExecMode = SeqExec, typename TCollisionDetector = FCollisionDetector>
      requires(IS_EXEC_MODE_V<TExecMode> && IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      EntityContainerView entities, TCollisionDetector&& collisionDetector, TFloatScalar tolerance = GA::BASE_TOLERANCE, TExecMode execMode = {}) const
    {
      return CollectCollidedEntities(entities, tolerance, collisionDetector, execMode);
    }

  public:
    // Get all entities that are intersected by the ray in order
    //
    // Accepted entityDistanceFn signatures:
    // * bool(EntityID)
    // * bool(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * bool(Entity)
    // * bool(Entity, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(EntityID)
    // * std::optional<TFloatScalar>(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(Entity)
    // * std::optional<TFloatScalar>(Entity, TVector rayBasePoint, TVector rayHeading)
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedAll(
      TVector const& rayBasePoint,
      TVector const& rayHeading,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxExaminationDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityRayHitTester = {}) const
    {
      assert(
        toleranceIncrement <= std::max<TFloatScalar>(tolerance * 10, TFloatScalar(0.1)) &&
        "toleranceIncrement seems to be large. Probably maxExaminationDistance is used.");

      if (Core::GetNodeCount() == 0 || maxExaminationDistance < TScalar(0))
        return {};
      if constexpr (std::is_floating_point_v<TScalar>)
      {
        if (detail::isnan(maxExaminationDistance))
          return {};
      }

      const auto rayHitTester = FloatGA::RayHitTester::Make(
        detail::ConvertPoint<FloatGA, GA>(rayBasePoint), detail::ConvertPoint<FloatGA, GA>(rayHeading), tolerance, toleranceIncrement);
      if (!rayHitTester)
        return {};

      auto const maxExaminationDistanceF = maxExaminationDistance == std::numeric_limits<TScalar>::max()
                                           ? std::numeric_limits<TFloatScalar>::max()
                                           : static_cast<TFloatScalar>(maxExaminationDistance);

      struct ItemDistance
      {
        TFloatScalar distance;
        auto operator<=>(ItemDistance const& rhs) const = default;
      };

      struct EntityDistance : ItemDistance
      {
        EntityID entityID;
        auto operator<=>(EntityDistance const& rhs) const { return ItemDistance::operator<=>(rhs); }
      };

      using EntityDistanceContainer = std::conditional_t<SHOULD_SORT_ENTITIES_BY_DISTANCE, std::vector<EntityDistance>, std::vector<EntityID>>;

      auto foundEntities = EntityDistanceContainer{};
      foundEntities.reserve(20);

      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        auto const nodeHit = rayHitTester->Hit(Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue));
        if (!nodeHit || nodeHit->enterDistance > maxExaminationDistanceF)
          return TraverseControl::SkipChildren;

        for (auto const entityID : Core::GetNodeEntities(nodeValue))
        {
          auto const& entityGeom = EA::GetGeometry(entities, entityID);
          auto const entityDistance = [&]() noexcept {
            if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
              return rayHitTester->Hit(detail::ConvertPoint<FloatGA, GA>(entityGeom));
            else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
              return rayHitTester->Hit(detail::ConvertBox<FloatGA, GA>(entityGeom));
            else
              static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
          }();
          if (!entityDistance)
            continue;

          if (entityDistance->enterDistance > maxExaminationDistanceF)
            continue;

          auto closestEntityDistance = entityDistance->enterDistance;
          if constexpr (!std::is_same_v<std::monostate, TEntityRayHitTester>)
          {
            auto result = TestEntity(entityRayHitTester, entityID, entities, rayBasePoint, rayHeading);
            if (!result)
              continue;

            if constexpr (SHOULD_SORT_ENTITIES_BY_DISTANCE && detail::IsStdOptionalV<decltype(result)>)
            {
              closestEntityDistance = *result;
            }
          }

          if constexpr (SHOULD_SORT_ENTITIES_BY_DISTANCE)
            detail::insert(foundEntities, EntityDistance{ { closestEntityDistance }, entityID });
          else
            detail::insert(foundEntities, entityID);
        }

        return TraverseControl::Continue;
      });

      if constexpr (!SHOULD_SORT_ENTITIES_BY_DISTANCE)
      {
        return foundEntities;
      }
      else
      {
        std::ranges::stable_sort(foundEntities);

        auto foundEntityIDs = std::vector<EntityID>(foundEntities.size());
        std::ranges::transform(foundEntities, foundEntityIDs.begin(), [](auto const& entityDistance) { return entityDistance.entityID; });
        return foundEntityIDs;
      }
    }

    // Get all entities which are intersected by the ray in order
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedAll(
      TRay const& ray,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxExaminationDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityRayHitTester = {}) const
    {
      return RayIntersectedAll<SHOULD_SORT_ENTITIES_BY_DISTANCE>(
        GA::GetRayOrigin(ray),
        GA::GetRayDirection(ray),
        entities,
        tolerance,
        toleranceIncrement,
        maxExaminationDistance,
        std::forward<TEntityRayHitTester>(entityRayHitTester));
    }

    // Get first entities that hit by the ray
    //
    // Accepted entityDistanceFn signatures:
    // * bool(EntityID)
    // * bool(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * bool(Entity)
    // * bool(Entity, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(EntityID)
    // * std::optional<TFloatScalar>(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(Entity)
    // * std::optional<TFloatScalar>(Entity, TVector rayBasePoint, TVector rayHeading)
    template<typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedFirst(
      TVector const& rayBasePoint,
      TVector const& rayHeading,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityRayHitTester = {}) const
    {
      if (Core::GetNodeCount() == 0 || maxDistance < TScalar(0))
        return {};
      if constexpr (std::is_floating_point_v<TScalar>)
      {
        if (detail::isnan(maxDistance))
          return {};
      }

      const auto rayHitTester = FloatGA::RayHitTester::Make(
        detail::ConvertPoint<FloatGA, GA>(rayBasePoint), detail::ConvertPoint<FloatGA, GA>(rayHeading), tolerance, toleranceIncrement);
      if (!rayHitTester)
        return {};

      struct Candidate
      {
        EntityID entityID;
        TFloatScalar enterDistance;

        constexpr auto operator<=>(Candidate const& other) const noexcept { return enterDistance <=> other.enterDistance; }
      };

      const auto appliedTolerance = tolerance == 0 ? std::numeric_limits<TFloatScalar>::epsilon() : tolerance;

      // max-heap by enterDistance (largest enterDistance at top)
      auto maxDistanceHeap = std::priority_queue<Candidate, std::vector<Candidate>>{};
      auto maxExaminationDistance =
        maxDistance == std::numeric_limits<TScalar>::max() ? std::numeric_limits<TFloatScalar>::max() : static_cast<TFloatScalar>(maxDistance);
      TraverseNodesByPriority(
        [&, this, rayHitTester = *rayHitTester](auto const nodeValue, TFloatScalar nodeEnterDistance) {
          if (nodeEnterDistance > maxExaminationDistance)
            return TraverseControl::Terminate;

          for (auto const entityID : Core::GetNodeEntities(nodeValue))
          {
            auto const& entityGeom = EA::GetGeometry(entities, entityID);
            auto pickDomain = [&]() noexcept {
              if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
                return rayHitTester.Hit(detail::ConvertPoint<FloatGA, GA>(entityGeom));
              else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
                return rayHitTester.Hit(detail::ConvertBox<FloatGA, GA>(entityGeom));
              else
                static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
            }();
            if (!pickDomain)
              continue;

            if (pickDomain->enterDistance > maxExaminationDistance)
              continue;

            // furthest possible hit distance
            auto& [closestHitDistance, furthestPossibleHitDistance] = *pickDomain;
            if constexpr (!std::is_same_v<std::monostate, TEntityRayHitTester>)
            {
              auto result = TestEntity(entityRayHitTester, entityID, entities, rayBasePoint, rayHeading);
              if (!result)
                continue;

              if constexpr (detail::IsStdOptionalV<decltype(result)>)
              {
                assert(*result <= furthestPossibleHitDistance && "entityRayHitTester returned out of box result.");
                assert(*result >= closestHitDistance && "entityRayHitTester returned out of box result.");
                closestHitDistance = furthestPossibleHitDistance = *result;
              }
            }

            // push candidate
            maxDistanceHeap.push(Candidate{ entityID, closestHitDistance });

            // update bestExitDistance if this entity's exit is closer
            if (furthestPossibleHitDistance >= maxExaminationDistance)
              continue;

            maxExaminationDistance = (TFloatScalar(1) + toleranceIncrement) * furthestPossibleHitDistance + appliedTolerance;

            // drop any candidates whose enterDistance > new maxExaminationDistance
            while (!maxDistanceHeap.empty() && maxDistanceHeap.top().enterDistance > maxExaminationDistance)
              maxDistanceHeap.pop();
          }

          return TraverseControl::Continue;
        },
        [&, this, rayHitTester = *rayHitTester](auto const nodeValue) -> std::optional<TFloatScalar> {
          auto result = rayHitTester.Hit(Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue));
          if (!result)
            return std::nullopt;

          return result->enterDistance;
        });

      // Max-heap pops yield candidates in descending enter-distance order (preserved for API compatibility).
      std::vector<EntityID> resultEntityIDs;
      resultEntityIDs.reserve(maxDistanceHeap.size());
      for (; !maxDistanceHeap.empty(); maxDistanceHeap.pop())
        resultEntityIDs.push_back(maxDistanceHeap.top().entityID);

      return resultEntityIDs;
    }

    // Get first entities that hit by the ray
    //
    // Accepted entityDistanceFn signatures:
    // * bool(EntityID)
    // * bool(EntityID, TVector)
    // * bool(Entity)
    // * bool(Entity, TVector)
    // * std::optional<TScalar>(EntityID)
    // * std::optional<TScalar>(EntityID, TVector)
    // * std::optional<TScalar>(Entity)
    // * std::optional<TScalar>(Entity, TVector)
    template<typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedFirst(
      TRay const& ray,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityHitTester = {}) const
    {
      return RayIntersectedFirst(
        GA::GetRayOrigin(ray), GA::GetRayDirection(ray), entities, tolerance, toleranceIncrement, maxDistance, std::forward<TEntityRayHitTester>(entityHitTester));
    }

    // Compare tree equality
    template<typename TOtherCore>
    bool IsEqualTo(OrthoTreeQueryBase<TOtherCore> const& otherTree, TFloatScalar tolerance = GA::BASE_TOLERANCE) const
    {
      if (Core::GetMaxDepthID() != otherTree.GetMaxDepthID() || Core::GetMaxElementNum() != otherTree.GetMaxElementNum())
        return false;

      if (Core::GetNodeCount() != otherTree.GetNodeCount())
        return false;

      if (Core::GetNodeCount() == 0)
        return true;

      return AreNodesEqual(otherTree, Core::GetRootNodeID(), otherTree.GetRootNodeID(), tolerance);
    }

  private:
    template<typename TOtherCore>
    bool AreNodesEqual(OrthoTreeQueryBase<TOtherCore> const& otherTree, NodeID keyL, typename TOtherCore::NodeID keyR, TFloatScalar tolerance) const
    {
      auto const nodeL = Core::GetNodeValue(keyL);
      auto const nodeR = otherTree.GetNodeValue(keyR);

      // 1. Entities Check
      auto const entitiesL = Core::GetNodeEntities(nodeL);
      auto const entitiesR = otherTree.GetNodeEntities(nodeR);
      if (entitiesL.size() != entitiesR.size())
        return false;

      if (entitiesL.size() > 0)
      {
        auto setL = std::vector<EntityID>(entitiesL.begin(), entitiesL.end());
        auto setR = std::vector<typename TOtherCore::EntityID>(entitiesR.begin(), entitiesR.end());
        std::sort(setL.begin(), setL.end());
        std::sort(setR.begin(), setR.end());
        for (size_t i = 0; i < setL.size(); ++i)
          if (setL[i] != setR[i])
            return false;
      }

      // 2. Geometry Check: node boxes must be equal (not just overlapping)
      using OtherFloatGA = typename TOtherCore::FloatGA;
      auto const boxL = Core::GetNodeBox(nodeL);
      auto const boxR = otherTree.TOtherCore::GetNodeBox(nodeR);
      auto const areBoxesEqualWithinTol = [tolerance](auto const& bL, auto const& bR) noexcept {
        for (dim_t d = 0; d < GA::DIMENSION_NO; ++d)
        {
          if (
            std::abs(FloatGA::GetBoxMinC(bL, d) - static_cast<TFloatScalar>(OtherFloatGA::GetBoxMinC(bR, d))) > tolerance ||
            std::abs(FloatGA::GetBoxMaxC(bL, d) - static_cast<TFloatScalar>(OtherFloatGA::GetBoxMaxC(bR, d))) > tolerance)
            return false;
        }
        return true;
      };
      if (!areBoxesEqualWithinTol(boxL, boxR))
        return false;

      // 3. Children Check: pair children by bounding box + subtree isomorphism (bitshift-free for 1D-63D, safe under MBR/BVH)
      auto const& childrenL = Core::GetNodeChildren(nodeL);
      auto const& childrenR = otherTree.TOtherCore::GetNodeChildren(nodeR);
      if (childrenL.size() != childrenR.size())
        return false;

      auto const childCount = static_cast<std::size_t>(childrenL.size());
      if (childCount == 0)
        return true;

      struct ChildInfoL
      {
        NodeID id;
        NodeBox box;
        std::size_t entityCount;
        std::size_t subChildCount;
      };
      struct ChildInfoR
      {
        typename TOtherCore::NodeID id;
        typename OtherFloatGA::Box box;
        std::size_t entityCount;
        std::size_t subChildCount;
      };

      std::vector<ChildInfoL> infoL;
      infoL.reserve(childCount);
      for (auto const cid : childrenL)
      {
        auto const cnode = Core::GetNodeValue(cid);
        infoL.push_back({ cid, Core::GetNodeBox(cnode), Core::GetNodeEntities(cnode).size(), Core::GetNodeChildren(cnode).size() });
      }

      std::vector<ChildInfoR> infoR;
      infoR.reserve(childCount);
      for (auto const cid : childrenR)
      {
        auto const cnode = otherTree.TOtherCore::GetNodeValue(cid);
        infoR.push_back(
          { cid, otherTree.TOtherCore::GetNodeBox(cnode), otherTree.GetNodeEntities(cnode).size(), otherTree.TOtherCore::GetNodeChildren(cnode).size() });
      }

      std::vector<bool> usedR(childCount, false);
      auto matchChild = [&](auto& self, std::size_t idxL) noexcept -> bool {
        if (idxL == childCount)
          return true;

        auto const& cL = infoL[idxL];
        for (std::size_t idxR = 0; idxR < childCount; ++idxR)
        {
          if (usedR[idxR])
            continue;

          auto const& cR = infoR[idxR];
          if (cL.entityCount != cR.entityCount || cL.subChildCount != cR.subChildCount)
            continue;
          if (!areBoxesEqualWithinTol(cL.box, cR.box))
            continue;
          if (!AreNodesEqual(otherTree, cL.id, cR.id, tolerance))
            continue;

          usedR[idxR] = true;
          if (self(self, idxL + 1))
            return true;
          usedR[idxR] = false;
        }
        return false;
      };

      return matchChild(matchChild, 0);
    }
  };

} // namespace OrthoTree


//////////////////////////////////////////////////////////////////////////
// Container type to make easier the OrthoTree usage
//////////////////////////////////////////////////////////////////////////


namespace OrthoTree
{
  template<typename TOrthoTreeCore>
  class OrthoTreeManaged
  {
  public:
    using CONFIG = typename TOrthoTreeCore::CONFIG;

    using GA = typename TOrthoTreeCore::GA;

    using TScalar = typename GA::Scalar;
    using TFloatScalar = typename GA::FloatScalar;
    using TVector = typename GA::Vector;
    using TBox = typename GA::Box;
    using TRay = typename GA::Ray;
    using TPlane = typename GA::Plane;

    using EA = typename TOrthoTreeCore::EA;
    using Entity = typename EA::Entity;
    using EntityID = typename EA::EntityID;
    using EntityContainer = EA::EntityContainer;
    using EntityContainerView = typename EA::EntityContainerView;

    using QueryCondition = typename TOrthoTreeCore::QueryCondition;

  protected:
    TOrthoTreeCore m_tree;
    EntityContainer m_entities;

  private:
    static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

    template<typename TArchive, typename TOrthoTreeCore_>
    friend void serialize(TArchive& ar, OrthoTreeManaged<TOrthoTreeCore_>& core);

  protected:
    template<typename TExecMode>
    constexpr void FinalizeCreateWithBoxSpace(
      bool isAllCreated, std::optional<depth_t> maxDepthID, std::optional<TBox> boxSpace, std::size_t maxElementNoInNode, TExecMode execMode)
    {
      if (isAllCreated)
        return;

      auto keptIDs = m_tree.GetEntitiesBreadthFirst();
      if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
      {
        auto keptSet = std::unordered_set<EntityID, typename EA::Hash>(keptIDs.begin(), keptIDs.end());
        std::vector<EntityID> toRemove;
        for (auto const& item : m_entities)
        {
          auto const id = EA::GetEntityID(m_entities, item);
          if (!keptSet.contains(id))
            toRemove.push_back(id);
        }
        for (auto const& id : toRemove)
          EA::Erase(m_entities, id);
      }
      else if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex && requires(EntityContainer& c) {
                           c.resize(std::size_t{});
                           c[std::size_t{}];
                         })
      {
        std::sort(keptIDs.begin(), keptIDs.end());
        std::size_t writeIdx = 0;
        for (auto const id : keptIDs)
        {
          auto const readIdx = static_cast<std::size_t>(id);
          if (writeIdx != readIdx)
            m_entities[writeIdx] = std::move(m_entities[readIdx]);
          ++writeIdx;
        }
        m_entities.resize(writeIdx);

        if constexpr (requires { m_tree.Reset(); })
          m_tree.Reset();
        else
          m_tree = TOrthoTreeCore{};

        TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
      }
    }

  private:
    template<typename TCandidate>
    constexpr EntityID GetEntityIDForCandidate(TCandidate const& candidate) const noexcept
    {
      if constexpr (std::same_as<std::remove_cvref_t<TCandidate>, Entity>)
        return EA::GetEntityID(m_entities, candidate);
      else if constexpr (detail::HasFirst<Entity> && detail::HasFirst<TCandidate>)
        return static_cast<EntityID>(candidate.first);
      else
        return EA::GetEntityID(m_entities, candidate);
    }

  public: // Constructors
    constexpr explicit OrthoTreeManaged() noexcept = default;

  public: // Constructors without box space
    // Constructor for any contiguous container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      std::span<Entity const> const& geometryCollection,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(geometryCollection.begin(), geometryCollection.end())
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    // Constructor for any copyable container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      EntityContainer const& geometryCollection, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {})
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(geometryCollection)
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    // Constructor for any movable container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      EntityContainer&& geometryCollection, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {})
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(std::move(geometryCollection))
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    // Constructor for any contiguous container with compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(
      TExecMode execMode, std::span<Entity const> const& geometryCollection, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(geometryCollection.begin(), geometryCollection.end())
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    // Constructor for any copyable container compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(
      TExecMode execMode, EntityContainer const& geometryCollection, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(geometryCollection)
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    // Constructor for any movable container with compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(TExecMode execMode, EntityContainer&& geometryCollection, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(std::move(geometryCollection))
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      std::span<Entity const> const& entities, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {})
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateSimple<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = EntityContainer(entities.begin(), entities.end());
      TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxElementNoInNode, execMode);
      return otc;
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      EntityContainer const& entities, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {})
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = entities;
      TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxElementNoInNode, execMode);
      return otc;
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      EntityContainer&& entities, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {})
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = std::move(entities);
      TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxElementNoInNode, execMode);
      return otc;
    }


  public: // Constructors with box space
    explicit OrthoTreeManaged(
      TBox const& boxSpace, std::optional<depth_t> maxDepthID = std::nullopt, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    {
      constexpr depth_t defaultMaxDepth = []() consteval {
        if constexpr (requires { TOrthoTreeCore::SI::MAX_THEORETICAL_DEPTH_ID; })
          return std::min(CONFIG::MAX_ALLOWED_DEPTH_ID, TOrthoTreeCore::SI::MAX_THEORETICAL_DEPTH_ID);
        else
          return CONFIG::MAX_ALLOWED_DEPTH_ID;
      }();
      m_tree.Init(boxSpace, maxDepthID.value_or(defaultMaxDepth), maxElementNoInNode);
    }

    // Constructor for any contiguous container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      std::span<Entity const> const& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(geometryCollection.begin(), geometryCollection.end())
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    // Constructor for any copyable container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      EntityContainer const& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(geometryCollection)
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    // Constructor for any movable container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      EntityContainer&& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(std::move(geometryCollection))
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    // Constructor for any contiguous container with compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(
      TExecMode execMode,
      std::span<Entity const> const& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(geometryCollection.begin(), geometryCollection.end())
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    // Constructor for any copyable container compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(
      TExecMode execMode,
      EntityContainer const& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(geometryCollection)
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    // Constructor for any movable container with compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(
      TExecMode execMode,
      EntityContainer&& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(std::move(geometryCollection))
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      std::span<Entity const> const& entities,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = EntityContainer(entities.begin(), entities.end());
      bool const isAllCreated = TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      otc.FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
      return otc;
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      EntityContainer const& entities,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = entities;
      bool const isAllCreated = TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      otc.FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
      return otc;
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      EntityContainer&& entities,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = std::move(entities);
      bool const isAllCreated = TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      otc.FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
      return otc;
    }

  public: // Member functions
    constexpr TOrthoTreeCore const& GetCore() const noexcept { return m_tree; }
    constexpr EntityContainer const& GetData() const noexcept { return m_entities; }

    constexpr TBox GetBox() const noexcept { return m_tree.GetBox(); }

    constexpr void Init(TBox const& boxSpace, depth_t maxDepthID, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
    {
      m_tree.Init(boxSpace, maxDepthID, maxElementNoInNode);
    }

    // Get entity by ID
    constexpr decltype(auto) Get(EntityID entityID) const noexcept { return EA::GetEntity(m_entities, entityID); }

    // Add entity with tree rebalancing
    template<typename TEntity = Entity>
    constexpr std::optional<EntityID> Add(TEntity&& newEntity, InsertionMode insertionMode = InsertionMode::Balanced)
      requires(std::is_convertible_v<TEntity, Entity>)
    {
      if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
      {
        auto const entityID = GetEntityIDForCandidate(newEntity);
        if (EA::Contains(m_entities, entityID))
          return std::nullopt;
      }

      auto const newEntityID = EA::Insert(m_entities, std::forward<TEntity>(newEntity));
      bool isInserted = false;
      switch (insertionMode)
      {
      case InsertionMode::Balanced: isInserted = m_tree.Insert(newEntityID, EA::GetGeometry(m_entities, newEntityID), m_entities); break;
      case InsertionMode::LowestLeaf:
      case InsertionMode::ExistingLeaf:
        isInserted = m_tree.InsertIntoLeaf(newEntityID, EA::GetGeometry(m_entities, newEntityID), insertionMode);
        break;
      }

      if (!isInserted)
      {
        EA::Erase(m_entities, newEntityID);
        return std::nullopt;
      }

      return newEntityID;
    }

    // Add entity with tree rebalancing if it is not yet added
    template<typename TEntity = Entity>
    constexpr std::optional<EntityID> AddUnique(
      TEntity&& newEntity, TFloatScalar tolerance = GA::BASE_TOLERANCE, InsertionMode insertionMode = InsertionMode::Balanced)
      requires(std::is_convertible_v<TEntity, Entity>)
    {
      if constexpr (std::same_as<std::remove_cvref_t<TEntity>, Entity>)
      {
        if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
        {
          auto const entityID = EA::GetEntityID(m_entities, newEntity);
          if (EA::Contains(m_entities, entityID))
            return std::nullopt;
        }

        if (m_tree.Contains(EA::GetGeometry(newEntity), m_entities, tolerance))
          return std::nullopt;

        return Add(std::forward<TEntity>(newEntity), insertionMode);
      }
      else
      {
        if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
        {
          auto const entityID = GetEntityIDForCandidate(newEntity);
          if (EA::Contains(m_entities, entityID))
            return std::nullopt;
        }

        Entity convertedEntity(std::forward<TEntity>(newEntity));
        if (m_tree.Contains(EA::GetGeometry(convertedEntity), m_entities, tolerance))
          return std::nullopt;

        return Add(std::move(convertedEntity), insertionMode);
      }
    }

    // Add multiple entities (Bulk Insertion)
    // Accepted entity ranges:
    // - TContainer<Entity>
    // Note:
    // - If the container is not keyed, if any entity is failed to insert, nothing will be inserted.
    // - The tree will not be rebalanced after insertion.
    template<typename TEntityRange, typename TExecMode = SeqExec>
    constexpr bool Add(TEntityRange&& newEntities, TExecMode execMode = {})
      requires(requires { newEntities.size(); } && !std::is_same_v<std::remove_cvref_t<TEntityRange>, Entity>)
    {
      if (newEntities.empty())
        return true;

      if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
      {
        using EntityGeometry = typename EA::Geometry;
        auto seenIDs = std::unordered_set<EntityID, typename EA::Hash>{};
        auto uniqueTreeInputs = std::vector<std::pair<EntityID, EntityGeometry>>{};
        uniqueTreeInputs.reserve(newEntities.size());

        bool hasDuplicateKey = false;
        for (auto const& entity : newEntities)
        {
          auto const id = GetEntityIDForCandidate(entity);
          if (EA::Contains(m_entities, id) || !seenIDs.insert(id).second)
          {
            hasDuplicateKey = true;
            continue;
          }
          uniqueTreeInputs.emplace_back(id, EA::GetGeometry(entity));
        }

        if (uniqueTreeInputs.empty())
          return !hasDuplicateKey;

        auto failedEntities = std::unordered_set<EntityID, typename EA::Hash>{};
        auto const isAllEntitiesInserted = m_tree.Insert(uniqueTreeInputs, m_entities, execMode, &failedEntities);

        if constexpr (requires { m_entities.reserve(0); })
          m_entities.reserve(m_entities.size() + uniqueTreeInputs.size() - failedEntities.size());

        for (auto&& entity : newEntities)
        {
          auto const id = GetEntityIDForCandidate(entity);
          if (EA::Contains(m_entities, id) || failedEntities.contains(id))
            continue;

          if constexpr (!std::is_lvalue_reference_v<TEntityRange> && !std::ranges::view<std::remove_cvref_t<TEntityRange>>)
            EA::Insert(m_entities, std::move(entity));
          else
            EA::Insert(m_entities, entity);
        }

        return isAllEntitiesInserted && !hasDuplicateKey;
      }
      else
      {
        auto failedEntities = std::unordered_set<EntityID, typename EA::Hash>{};
        auto const isAllEntitiesInserted = m_tree.Insert(newEntities, m_entities, execMode, &failedEntities);
        if (!isAllEntitiesInserted)
          return false;

        if constexpr (requires { m_entities.reserve(0); })
          m_entities.reserve(m_entities.size() + newEntities.size());

        for (auto&& entity : newEntities)
        {
          if constexpr (!std::is_lvalue_reference_v<TEntityRange> && !std::ranges::view<std::remove_cvref_t<TEntityRange>>)
            EA::Insert(m_entities, std::move(entity));
          else
            EA::Insert(m_entities, entity);
        }

        return true;
      }
    }

    // Replace entity to the changedEntity
    template<typename TEntity = Entity>
    constexpr bool Update(EntityID entityID, TEntity&& changedEntity, InsertionMode insertionMode = InsertionMode::Balanced)
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && std::is_convertible_v<TEntity, Entity>)
    {
      if (!EA::Contains(m_entities, entityID))
        return false;

      auto oldEntity = EA::Exchange(m_entities, entityID, std::forward<decltype(changedEntity)>(changedEntity));
      bool isInserted = false;
      switch (insertionMode)
      {
      case InsertionMode::Balanced:
        isInserted = m_tree.Update(entityID, EA::GetGeometry(oldEntity), EA::GetGeometry(m_entities, entityID), m_entities);
        break;

      case InsertionMode::ExistingLeaf:
      case InsertionMode::LowestLeaf:
        isInserted = m_tree.Update(entityID, EA::GetGeometry(oldEntity), EA::GetGeometry(m_entities, entityID), insertionMode);
        break;
      }

      if (!isInserted)
        EA::Exchange(m_entities, entityID, std::move(oldEntity));

      return isInserted;
    }

    // Replace entity to the changedEntity
    template<typename TEntity = Entity>
    constexpr bool Update(TEntity&& changedEntity, InsertionMode insertionMode = InsertionMode::Balanced)
      requires(EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::is_convertible_v<TEntity, Entity>)
    {
      auto const entityID = GetEntityIDForCandidate(changedEntity);
      if (!EA::Contains(m_entities, entityID))
        return false;

      auto oldEntity = EA::Exchange(m_entities, entityID, std::forward<TEntity>(changedEntity));

      bool isInserted = false;
      switch (insertionMode)
      {
      case InsertionMode::Balanced:
        isInserted = m_tree.Update(entityID, EA::GetGeometry(oldEntity), EA::GetGeometry(m_entities, entityID), m_entities);
        break;

      case InsertionMode::ExistingLeaf:
      case InsertionMode::LowestLeaf:
        isInserted = m_tree.Update(entityID, EA::GetGeometry(oldEntity), EA::GetGeometry(m_entities, entityID), insertionMode);
        break;
      }

      if (!isInserted)
        EA::Exchange(m_entities, entityID, std::move(oldEntity));

      return isInserted;
    }

    // Batch update multiple entities
    // Accepted updatedEntities ranges:
    // - EntityKeyed: range of Entity (or convertible to Entity)
    // - Indexed (ContiguousIndex / StableIndex):
    //   * Sparse range of [EntityID, Entity] pairs/tuples
    //   * Full contiguous range of Entity (e.g., std::span<Entity const>, std::vector<Entity>) updating indices 0..size-1
    // Duplicate EntityIDs in the batch follow last-write-wins semantics.
    // Valid entries are applied even if some entries fail (missing ID or out-of-space when disallowed);
    // failed entries keep their previous state in both m_tree and m_entities.
    // Returns TOrthoTreeCore::UpdateResult containing any failed EntityIDs (convertible to bool for success check).
    template<typename TUpdateRange, typename TExecMode = SeqExec>
    constexpr auto Update(TUpdateRange&& updatedEntities, TExecMode execMode = {})
      requires(
        std::ranges::input_range<TUpdateRange> && !std::same_as<std::remove_cvref_t<TUpdateRange>, EntityID> &&
        !std::convertible_to<TUpdateRange, Entity> &&
        (std::same_as<std::remove_cvref_t<TExecMode>, SeqExec> || std::same_as<std::remove_cvref_t<TExecMode>, ParExec>))
    {
      using UpdateResult = typename TOrthoTreeCore::UpdateResult;
      using RawRangeT = std::remove_cvref_t<TUpdateRange>;
      using ValueT = std::remove_cvref_t<std::ranges::range_value_t<TUpdateRange>>;

      if constexpr (std::ranges::sized_range<TUpdateRange>)
      {
        if (std::ranges::empty(updatedEntities))
          return UpdateResult{};
      }

      constexpr bool CAN_MOVE_ELEMENTS =
        !std::is_lvalue_reference_v<TUpdateRange> && !std::is_const_v<std::remove_reference_t<TUpdateRange>> && !std::ranges::view<RawRangeT>;

      if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
      {
        auto applyKeyed = [&](auto&& range, auto&& canMoveFlag) -> UpdateResult {
          constexpr bool MOVE_ELEMS = std::decay_t<decltype(canMoveFlag)>::value;
          auto result = m_tree.Update(range, m_entities, execMode);

          for (auto&& entity : range)
          {
            auto const id = GetEntityIDForCandidate(entity);
            if ((!result.failedEntities.empty() && result.failedEntities.contains(id)) || !EA::Contains(m_entities, id))
              continue;

            if constexpr (MOVE_ELEMS)
              EA::Exchange(m_entities, id, std::move(entity));
            else
              EA::Exchange(m_entities, id, entity);
          }

          return result;
        };

        if constexpr (std::ranges::forward_range<TUpdateRange>)
        {
          return applyKeyed(updatedEntities, std::bool_constant<CAN_MOVE_ELEMENTS>{});
        }
        else
        {
          auto materialized = std::vector<ValueT>{};
          for (auto&& item : updatedEntities)
            materialized.emplace_back(std::forward<decltype(item)>(item));
          if (materialized.empty())
            return UpdateResult{};
          return applyKeyed(materialized, std::true_type{});
        }
      }
      else
      {
        constexpr bool IS_CONTIGUOUS_ENTITY_RANGE = std::ranges::contiguous_range<TUpdateRange> && std::convertible_to<ValueT, Entity>;
        if constexpr (IS_CONTIGUOUS_ENTITY_RANGE)
        {
          auto result = m_tree.Update(updatedEntities, m_entities, execMode);

          auto const commitCount = std::min<std::size_t>(std::ranges::size(updatedEntities), EA::GetEntityCount(m_entities));
          auto* dataPtr = std::ranges::data(updatedEntities);
          for (std::size_t i = 0; i < commitCount; ++i)
          {
            auto const id = static_cast<EntityID>(i);
            if ((!result.failedEntities.empty() && result.failedEntities.contains(id)) || !EA::Contains(m_entities, id))
              continue;

            if constexpr (CAN_MOVE_ELEMENTS)
              EA::Exchange(m_entities, id, std::move(dataPtr[i]));
            else
              EA::Exchange(m_entities, id, dataPtr[i]);
          }

          return result;
        }
        else
        {
          auto applySparseIndexed = [&](auto&& range, auto&& canMoveFlag) -> UpdateResult {
            constexpr bool MOVE_ELEMS = std::decay_t<decltype(canMoveFlag)>::value;
            using ElemT = std::remove_cvref_t<std::ranges::range_value_t<decltype(range)>>;

            auto result = [&]() -> UpdateResult {
              if constexpr (requires(ElemT const& v) {
                              { v.first } -> std::convertible_to<EntityID>;
                              { v.second } -> std::convertible_to<typename EA::Geometry>;
                            })
              {
                return m_tree.Update(range, m_entities, execMode);
              }
              else if constexpr (std::same_as<Entity, typename EA::Geometry>)
              {
                return m_tree.Update(range, m_entities, execMode);
              }
              else
              {
                auto treeInputs = std::vector<std::pair<EntityID, typename EA::Geometry>>{};
                if constexpr (std::ranges::sized_range<decltype(range)>)
                  treeInputs.reserve(std::ranges::size(range));
                for (auto const& item : range)
                {
                  auto const& [rawId, entityVal] = item;
                  treeInputs.emplace_back(static_cast<EntityID>(rawId), EA::GetGeometry(entityVal));
                }
                return m_tree.Update(treeInputs, m_entities, execMode);
              }
            }();

            for (auto&& item : range)
            {
              auto&& [rawId, entityVal] = item;
              auto const id = static_cast<EntityID>(rawId);
              if ((!result.failedEntities.empty() && result.failedEntities.contains(id)) || !EA::Contains(m_entities, id))
                continue;

              if constexpr (MOVE_ELEMS)
                EA::Exchange(m_entities, id, std::move(entityVal));
              else
                EA::Exchange(m_entities, id, entityVal);
            }

            return result;
          };

          if constexpr (std::ranges::forward_range<TUpdateRange>)
          {
            return applySparseIndexed(updatedEntities, std::bool_constant<CAN_MOVE_ELEMENTS>{});
          }
          else
          {
            auto materialized = std::vector<ValueT>{};
            for (auto&& item : updatedEntities)
              materialized.emplace_back(std::forward<decltype(item)>(item));
            if (materialized.empty())
              return UpdateResult{};
            return applySparseIndexed(materialized, std::true_type{});
          }
        }
      }
    }

    // Erase entity by ID
    bool Erase(EntityID entityID)
    {
      if (!EA::Contains(m_entities, entityID))
        return false;

      bool const isErased = [&]() {
        if constexpr (CONFIG::USE_REVERSE_MAPPING)
          return m_tree.Erase(entityID);
        else
          return m_tree.Erase(entityID, EA::GetGeometry(m_entities, entityID));
      }();
      if (!isErased)
        return false;

      EA::Erase(m_entities, entityID);
      return true;
    }

    // Clear the tree: remove all node and entity.
    void Clear() noexcept
    {
      if constexpr (requires { m_tree.Clear(); })
        m_tree.Clear();
      else
        m_tree = TOrthoTreeCore{};
      EA::Clear(m_entities);
    }

    // Reset the tree: Same as clear but also reset the handled domain
    void Reset() noexcept
    {
      if constexpr (requires { m_tree.Reset(); })
        m_tree.Reset();
      else
        m_tree = TOrthoTreeCore{};
      EA::Clear(m_entities);
    }

    template<typename TExecMode = SeqExec>
    void Move(TVector const& moveVector, TExecMode execMode = SEQ_EXEC)
    {
      m_tree.Move(moveVector, execMode);

      ORTHOTREE_EXEC_POL_DEF(ep); // GCC 11.3
      std::for_each(ORTHOTREE_EXEC_POL_ADD(ep) m_entities.begin(), m_entities.end(), [&moveVector](auto& entity) {
        if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        {
          EA::SetGeometry(entity, GA::Add(EA::GetGeometry(entity), moveVector));
        }
        else
        {
          auto box = EA::GetGeometry(entity);
          GA::MoveBox(box, moveVector);
          EA::SetGeometry(entity, box);
        }
      });
    }

    // Collect all entity ID in breadth-first traverse order
    std::vector<EntityID> GetEntitiesBreadthFirst() const { return m_tree.GetEntitiesBreadthFirst(); }

    // Collect all entity ID in depth-first traverse order
    std::vector<EntityID> GetEntitiesDepthFirst() const { return m_tree.GetEntitiesDepthFirst(); }

    // Visit entities in breadth first order
    template<typename TProcedure>
    constexpr void TraverseEntitiesBreadthFirst(TProcedure&& procedure) const
    {
      m_tree.TraverseEntitiesBreadthFirst(std::forward<TProcedure>(procedure));
    }

    // Visit entities in depth first order
    template<typename TProcedure>
    constexpr void TraverseEntitiesDepthFirst(TProcedure&& procedure) const
    {
      m_tree.TraverseEntitiesDepthFirst(std::forward<TProcedure>(procedure));
    }

    // Visit entities in priority order
    template<typename TProcedure, typename TPriorityCalculator>
    constexpr void TraverseEntitiesByPriority(TProcedure&& procedure, TPriorityCalculator&& priorityCalculator) const
    {
      m_tree.TraverseEntitiesByPriority(std::forward<TProcedure>(procedure), std::forward<TPriorityCalculator>(priorityCalculator));
    }

    // Pick search
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PickSearch):
    // * bool(EntityID)
    // * bool(EntityID, TVector&)
    // * bool(Entity)
    // * bool(Entity, TVector&)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PickSearch(TVector const& pickPoint, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return m_tree.PickSearch(pickPoint, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Range search
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::RangeSearch):
    // * bool(EntityID)
    // * bool(EntityID, TVector&)
    // * bool(Entity)
    // * bool(Entity, TVector&)
    template<typename TTester = std::monostate>
    std::vector<EntityID> RangeSearch(
      TBox const& range, RangeSearchMode rangeSearchMode = RangeSearchMode::Inside, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return m_tree.RangeSearch(range, m_entities, rangeSearchMode, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane segmentation, get all elements in positive side (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlanePositiveSegmentation):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlanePositiveSegmentation(
      TScalar distanceOfOrigo, TVector const& planeNormal, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return m_tree.PlanePositiveSegmentation(distanceOfOrigo, planeNormal, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane segmentation, get all elements in positive side (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlanePositiveSegmentation):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlanePositiveSegmentation(TPlane const& plane, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return m_tree.PlanePositiveSegmentation(plane, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane segmentation, get all elements in positive side (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::FrustumCulling):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> FrustumCulling(std::span<TPlane const> const& boundaryPlanes, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return m_tree.FrustumCulling(boundaryPlanes, m_entities, tolerance, std::forward<TTester>(tester));
    }

    using FrustumCondition = TOrthoTreeCore::FrustumCondition;
    using RangeCondition = TOrthoTreeCore::RangeCondition;
    using PlaneIntersectionCondition = TOrthoTreeCore::PlaneIntersectionCondition;
    using EntityIDCondition = TOrthoTreeCore::EntityIDCondition;
    using EntityCondition = TOrthoTreeCore::EntityCondition;

    static constexpr QueryCondition ByWithin(TBox const& range) noexcept { return TOrthoTreeCore::ByWithin(range); }
    static constexpr QueryCondition ByOverlaps(TBox const& range) noexcept { return TOrthoTreeCore::ByOverlaps(range); }
    static QueryCondition ByInFrustum(std::vector<std::pair<TPlane, bool>> boundaryPlanes)
    {
      return TOrthoTreeCore::ByInFrustum(std::move(boundaryPlanes));
    }
    static constexpr QueryCondition ByIntersecting(TPlane const& plane, TFloatScalar tolerance = GA::BASE_TOLERANCE) noexcept
    {
      return TOrthoTreeCore::ByIntersecting(plane, tolerance);
    }
    template<typename TPredicate>
      requires requires(TPredicate&& pred) { TOrthoTreeCore::BySatisfies(std::forward<TPredicate>(pred)); }
    static QueryCondition BySatisfies(TPredicate&& condition)
    {
      return TOrthoTreeCore::BySatisfies(std::forward<TPredicate>(condition));
    }

    // Complex query with multiple conditions. The conditions are combined with logical AND by default, but can be switched to OR by template parameter.
    // See the By* functions and the `FrustumCondition`/ `RangeCondition` / `PlaneIntersectionCondition`/ `EntityIDCondition`/ `EntityCondition` for the accepted condition signatures.
    template<LogicalOperator OP = LogicalOperator::And>
    std::vector<EntityID> Query(auto const& conditions, TFloatScalar tolerance = GA::BASE_TOLERANCE) const
    {
      return m_tree.template Query<OP>(conditions, m_entities, tolerance);
    }

    // K Nearest Neighbor
    //
    // Accepted entityDistanceFn signatures (same as OrthoTreeQueryBase::GetNearestNeighbors):
    // * bool(EntityID)
    // * bool(EntityID, TVector)
    // * bool(Entity)
    // * bool(Entity, TVector)
    // * std::optional<TScalar>(EntityID)
    // * std::optional<TScalar>(EntityID, TVector)
    // * std::optional<TScalar>(Entity)
    // * std::optional<TScalar>(Entity, TVector)
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TTester = std::monostate>
    std::vector<EntityID> GetNearestNeighbors(
      TVector const& pt,
      std::size_t k,
      TScalar maxDistanceWithin = std::numeric_limits<TScalar>::max(),
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TTester&& entityDistanceFn = {}) const
    {
      return m_tree.template GetNearestNeighbors<SHOULD_SORT_ENTITIES_BY_DISTANCE>(
        pt, k, maxDistanceWithin, m_entities, tolerance, std::forward<TTester>(entityDistanceFn));
    }

  public: // Collision detection
    using FCollisionDetector = typename TOrthoTreeCore::FCollisionDetector;

    // Collision detection between the contained elements
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::optional<FCollisionDetector>>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode> && TOrthoTreeCore::template IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      TFloatScalar tolerance = GA::BASE_TOLERANCE, TCollisionDetector const& collisionDetector = std::nullopt, TExecMode execMode = {}) const
    {
      return m_tree.template CollisionDetection<TExecMode>(m_entities, collisionDetector, tolerance, execMode);
    }

    // Collision detection between the contained elements with explicit execution mode
    template<typename TExecMode>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(TFloatScalar tolerance, TExecMode execMode) const
    {
      return m_tree.template CollisionDetection<TExecMode>(m_entities, tolerance, execMode);
    }

    // Collision detection with another tree
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::optional<FCollisionDetector>>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode> && TOrthoTreeCore::template IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      OrthoTreeManaged const& otherTree,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TCollisionDetector const& collisionDetector = std::nullopt,
      TExecMode execMode = {}) const
    {
      return m_tree.template CollisionDetection<TExecMode>(m_tree, m_entities, otherTree.m_tree, otherTree.m_entities, tolerance, collisionDetector, execMode);
    }

    // Collision detection with another tree with explicit execution mode
    template<typename TExecMode>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(OrthoTreeManaged const& otherTree, TFloatScalar tolerance, TExecMode execMode) const
    {
      return m_tree.template CollisionDetection<TExecMode>(m_tree, m_entities, otherTree.m_tree, otherTree.m_entities, tolerance, execMode);
    }

    // Collision detection between trees
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::optional<FCollisionDetector>>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode> && TOrthoTreeCore::template IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    static std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      OrthoTreeManaged const& leftTree,
      OrthoTreeManaged const& rightTree,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TCollisionDetector const& collisionDetector = std::nullopt,
      TExecMode execMode = {})
    {
      return leftTree.template CollisionDetection<TExecMode>(rightTree, tolerance, collisionDetector, execMode);
    }

    // Collision detection between trees with explicit execution mode
    template<typename TExecMode>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode>)
    static std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      OrthoTreeManaged const& leftTree, OrthoTreeManaged const& rightTree, TFloatScalar tolerance, TExecMode execMode)
    {
      return leftTree.template CollisionDetection<TExecMode>(rightTree, tolerance, execMode);
    }


  public: // Ray intersection
    // Get all entities that are intersected by the ray in order
    //
    // Accepted entity ray-hit tester signatures (same as OrthoTreeQueryBase::RayIntersectedAll/First):
    // * bool(EntityID)
    // * bool(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * bool(Entity)
    // * bool(Entity, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(EntityID)
    // * std::optional<TFloatScalar>(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(Entity)
    // * std::optional<TFloatScalar>(Entity, TVector rayBasePoint, TVector rayHeading)
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedAll(
      TVector const& rayBasePoint,
      TVector const& rayHeading,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityHitTester = {}) const
    {
      return m_tree.template RayIntersectedAll<SHOULD_SORT_ENTITIES_BY_DISTANCE>(
        rayBasePoint, rayHeading, m_entities, tolerance, toleranceIncrement, maxDistance, std::forward<TEntityRayHitTester>(entityHitTester));
    }

    // Get all entities that are intersected by the ray in order
    //
    // Accepted entity ray-hit tester signatures (same as OrthoTreeQueryBase::RayIntersectedAll/First):
    // * bool(EntityID)
    // * bool(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * bool(Entity)
    // * bool(Entity, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(EntityID)
    // * std::optional<TFloatScalar>(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(Entity)
    // * std::optional<TFloatScalar>(Entity, TVector rayBasePoint, TVector rayHeading)
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedAll(
      TRay const& ray,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityHitTester = {}) const
    {
      return m_tree.template RayIntersectedAll<SHOULD_SORT_ENTITIES_BY_DISTANCE>(
        GA::GetRayOrigin(ray),
        GA::GetRayDirection(ray),
        m_entities,
        tolerance,
        toleranceIncrement,
        maxDistance,
        std::forward<TEntityRayHitTester>(entityHitTester));
    }

    // Get first entities that hit by the ray
    //
    // Accepted entity ray-hit tester signatures (same as OrthoTreeQueryBase::RayIntersectedAll/First):
    // * bool(EntityID)
    // * bool(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * bool(Entity)
    // * bool(Entity, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(EntityID)
    // * std::optional<TFloatScalar>(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(Entity)
    // * std::optional<TFloatScalar>(Entity, TVector rayBasePoint, TVector rayHeading)
    template<typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedFirst(
      TVector const& rayBasePoint,
      TVector const& rayHeading,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityHitTester = {}) const
    {
      return m_tree.RayIntersectedFirst(
        rayBasePoint, rayHeading, m_entities, tolerance, toleranceIncrement, maxDistance, std::forward<TEntityRayHitTester>(entityHitTester));
    }

    // Get first entities that hit by the ray
    //
    // Accepted entity ray-hit tester signatures (same as OrthoTreeQueryBase::RayIntersectedAll/First):
    // * bool(EntityID)
    // * bool(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * bool(Entity)
    // * bool(Entity, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(EntityID)
    // * std::optional<TFloatScalar>(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(Entity)
    // * std::optional<TFloatScalar>(Entity, TVector rayBasePoint, TVector rayHeading)
    template<typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedFirst(
      TRay const& ray,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityHitTester = {}) const
    {
      return m_tree.RayIntersectedFirst(
        GA::GetRayOrigin(ray),
        GA::GetRayDirection(ray),
        m_entities,
        tolerance,
        toleranceIncrement,
        maxDistance,
        std::forward<TEntityRayHitTester>(entityHitTester));
    }

  public: // Plane
    // Hyperplane intersection (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlaneSearch):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneSearch(
      TScalar distanceOfOrigo, TVector const& planeNormal, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return m_tree.PlaneSearch(distanceOfOrigo, planeNormal, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane intersection using built-in plane
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlaneSearch):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneSearch(TPlane const& plane, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return m_tree.PlaneSearch(plane, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane intersection using built-in plane
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlaneSearch):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneIntersection(
      TScalar distanceOfOrigo, TVector const& planeNormal, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return m_tree.PlaneSearch(distanceOfOrigo, planeNormal, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane intersection using built-in plane
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlaneSearch):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneIntersection(TPlane const& plane, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const
    {
      return m_tree.PlaneSearch(plane, m_entities, tolerance, std::forward<TTester>(tester));
    }
  };
} // namespace OrthoTree


namespace OrthoTree
{
  template<typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  using DynamicOrthoTreeBase = OrthoTreeQueryBase<DynamicHashOrthoTreeCore<TEntityAdapter, TGeometryAdapter, TConfiguration>>;

  template<typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  using StaticOrthoTreeBase = OrthoTreeQueryBase<StaticLinearOrthoTreeCore<TEntityAdapter, TGeometryAdapter, TConfiguration>>;

  template<typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  using OrthoTreeBase = DynamicOrthoTreeBase<TEntityAdapter, TGeometryAdapter, TConfiguration>;

  // Tree aliases

  template<dim_t DIMENSION_NO, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true, NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MinPoint>
  using OrthoTreePointND = OrthoTree::OrthoTreeBase<
    std::conditional_t<IS_CONTIGUOUS_CONTAINER, PointEntitySpanAdapter<PointND<DIMENSION_NO, TScalar>>, PointEntityMapAdapter<PointND<DIMENSION_NO, TScalar>>>,
    GeneralGeometryAdapterND<DIMENSION_NO, TScalar>,
    PointConfiguration<NODE_GEOMETRY_STORAGE>>;

  template<dim_t DIMENSION_NO, bool IS_LOOSE_TREE = true, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true, NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MBR>
  using OrthoTreeBoxND = OrthoTree::OrthoTreeBase<
    std::conditional_t<IS_CONTIGUOUS_CONTAINER, BoxEntitySpanAdapter<BoundingBoxND<DIMENSION_NO, TScalar>>, BoxEntityMapAdapter<BoundingBoxND<DIMENSION_NO, TScalar>>>,
    GeneralGeometryAdapterND<DIMENSION_NO, TScalar>,
    BoxConfiguration<IS_LOOSE_TREE, NODE_GEOMETRY_STORAGE>>;

  template<dim_t DIMENSION_NO, typename TScalar, typename TEntityContainer, NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MinPoint>
  using OrthoTreePointNDUD = OrthoTree::OrthoTreeBase<
    PointEntityMapAdapter<PointND<DIMENSION_NO, TScalar>, TEntityContainer>,
    GeneralGeometryAdapterND<DIMENSION_NO, TScalar>,
    PointConfiguration<NODE_GEOMETRY_STORAGE>>;

  template<dim_t DIMENSION_NO, bool IS_LOOSE_TREE, typename TScalar, typename TEntityContainer, NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MBR>
  using OrthoTreeBoxNDUD = OrthoTree::OrthoTreeBase<
    BoxEntityMapAdapter<BoundingBoxND<DIMENSION_NO, TScalar>, TEntityContainer>,
    GeneralGeometryAdapterND<DIMENSION_NO, TScalar>,
    BoxConfiguration<IS_LOOSE_TREE, NODE_GEOMETRY_STORAGE>>;

  template<dim_t DIMENSION_NO, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true, NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MinPoint>
  using StaticOrthoTreePointND = OrthoTree::StaticOrthoTreeBase<
    std::conditional_t<IS_CONTIGUOUS_CONTAINER, PointEntitySpanAdapter<PointND<DIMENSION_NO, TScalar>>, PointEntityMapAdapter<PointND<DIMENSION_NO, TScalar>>>,
    GeneralGeometryAdapterND<DIMENSION_NO, TScalar>,
    PointConfiguration<NODE_GEOMETRY_STORAGE>>;

  template<dim_t DIMENSION_NO, bool IS_LOOSE_TREE = true, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true, NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MBR>
  using StaticOrthoTreeBoxND = OrthoTree::StaticOrthoTreeBase<
    std::conditional_t<IS_CONTIGUOUS_CONTAINER, BoxEntitySpanAdapter<BoundingBoxND<DIMENSION_NO, TScalar>>, BoxEntityMapAdapter<BoundingBoxND<DIMENSION_NO, TScalar>>>,
    GeneralGeometryAdapterND<DIMENSION_NO, TScalar>,
    BoxConfiguration<IS_LOOSE_TREE, NODE_GEOMETRY_STORAGE>>;

  template<dim_t DIMENSION_NO, typename TScalar, typename TEntityContainer, NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MinPoint>
  using StaticOrthoTreePointNDUD = OrthoTree::StaticOrthoTreeBase<
    PointEntityMapAdapter<PointND<DIMENSION_NO, TScalar>, TEntityContainer>,
    GeneralGeometryAdapterND<DIMENSION_NO, TScalar>,
    PointConfiguration<NODE_GEOMETRY_STORAGE>>;

  template<dim_t DIMENSION_NO, bool IS_LOOSE_TREE, typename TScalar, typename TEntityContainer, NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MBR>
  using StaticOrthoTreeBoxNDUD = OrthoTree::StaticOrthoTreeBase<
    BoxEntityMapAdapter<BoundingBoxND<DIMENSION_NO, TScalar>, TEntityContainer>,
    GeneralGeometryAdapterND<DIMENSION_NO, TScalar>,
    BoxConfiguration<IS_LOOSE_TREE, NODE_GEOMETRY_STORAGE>>;


  // Dualtree for points
  using DualtreePoint = OrthoTreePointND<1, BaseGeometryType>;

  // Dualtree for bounding boxes
  using DualtreeBox = OrthoTreeBoxND<1, true, BaseGeometryType>;

  // Quadtree for points
  using QuadtreePoint = OrthoTreePointND<2, BaseGeometryType>;

  // Quadtree for bounding boxes
  using QuadtreeBox = OrthoTreeBoxND<2, true, BaseGeometryType>;

  // Octree for points
  using OctreePoint = OrthoTreePointND<3, BaseGeometryType>;

  // Octree for bounding boxes
  using OctreeBox = OrthoTreeBoxND<3, true, BaseGeometryType>;

  // Hexatree for points
  using HexatreePoint = OrthoTreePointND<4, BaseGeometryType>;

  // Hexatree for bounding boxes
  using HexatreeBox = OrthoTreeBoxND<4, true, BaseGeometryType>;

  // OrthoTrees for higher dimensions
  using TreePoint16D = OrthoTreePointND<16, BaseGeometryType>;
  using TreeBox16D = OrthoTreeBoxND<16, true, BaseGeometryType>;


  // Dualtree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using DualtreeBoxs = OrthoTreeBoxND<1, IS_LOOSE_TREE, BaseGeometryType>;

  // Quadtree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using QuadtreeBoxs = OrthoTreeBoxND<2, IS_LOOSE_TREE, BaseGeometryType>;

  // Octree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using OctreeBoxs = OrthoTreeBoxND<3, IS_LOOSE_TREE, BaseGeometryType>;

  // Hexatree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using HexatreeBoxs = OrthoTreeBoxND<4, IS_LOOSE_TREE, BaseGeometryType>;

  // OrthoTrees for higher dimensions with split-depth settings
  template<bool IS_LOOSE_TREE>
  using TreeBox16Ds = OrthoTreeBoxND<16, IS_LOOSE_TREE, BaseGeometryType>;


  // OrthoTrees with std::unordered_map

  // std::unordered_map-based Dualtree for points
  using DualtreePointMap = OrthoTreePointND<1, BaseGeometryType, false>;

  // std::unordered_map-based Quadtree for points
  using QuadtreePointMap = OrthoTreePointND<2, BaseGeometryType, false>;

  // std::unordered_map-based Octree for points
  using OctreePointMap = OrthoTreePointND<3, BaseGeometryType, false>;

  // std::unordered_map-based Dualtree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using DualtreeBoxsMap = OrthoTreeBoxND<1, IS_LOOSE_TREE, BaseGeometryType, false>;
  using DualtreeBoxMap = OrthoTreeBoxND<1, true, BaseGeometryType, false>;

  // std::unordered_map-based Quadtree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using QuadtreeBoxsMap = OrthoTreeBoxND<2, IS_LOOSE_TREE, BaseGeometryType, false>;
  using QuadtreeBoxMap = OrthoTreeBoxND<2, true, BaseGeometryType, false>;
  using QuadreeBoxMap = QuadtreeBoxMap;

  // std::unordered_map-based Octree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using OctreeBoxsMap = OrthoTreeBoxND<3, IS_LOOSE_TREE, BaseGeometryType, false>;
  using OctreeBoxMap = OrthoTreeBoxND<3, true, BaseGeometryType, false>;


  template<
    dim_t DIMENSION_NO,
    typename TScalar = BaseGeometryType,
    typename TEntityAdapter = PointEntitySpanAdapter<PointND<DIMENSION_NO, TScalar>>,
    NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MinPoint>
  using TreePointEAND =
    OrthoTree::OrthoTreeBase<TEntityAdapter, GeneralGeometryAdapterND<DIMENSION_NO, TScalar>, PointConfiguration<NODE_GEOMETRY_STORAGE>>;

  template<
    dim_t DIMENSION_NO,
    bool IS_LOOSE_TREE = true,
    typename TScalar = BaseGeometryType,
    typename TEntityAdapter = BoxEntitySpanAdapter<BoundingBoxND<DIMENSION_NO, TScalar>>,
    NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MBR>
  using TreeBoxEAND =
    OrthoTree::OrthoTreeBase<TEntityAdapter, GeneralGeometryAdapterND<DIMENSION_NO, TScalar>, BoxConfiguration<IS_LOOSE_TREE, NODE_GEOMETRY_STORAGE>>;


  // User-defined container-based Quadtree for points
  template<typename EntityAdapter>
  using QuadtreePointUDMap = TreePointEAND<2, BaseGeometryType, EntityAdapter>;

  // User-defined container-based Octree for points
  template<typename EntityAdapter>
  using OctreePointUDMap = TreePointEAND<3, BaseGeometryType, EntityAdapter>;

  // User-defined container-based Quadtree for bounding boxes
  template<typename EntityAdapter>
  using QuadtreeBoxUDMap = TreeBoxEAND<2, true, BaseGeometryType, EntityAdapter>;
  template<typename EntityAdapter>
  using QuadreeBoxUDMap = QuadtreeBoxUDMap<EntityAdapter>;

  // User-defined container-based Octree for bounding boxes
  template<typename EntityAdapter>
  using OctreeBoxUDMap = TreeBoxEAND<3, true, BaseGeometryType, EntityAdapter>;

  // User-defined container-based Quadtree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE, typename EntityAdapter>
  using QuadtreeBoxsUDMap = TreeBoxEAND<2, IS_LOOSE_TREE, BaseGeometryType, EntityAdapter>;

  // User-defined container-based Octree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE, typename EntityAdapter>
  using OctreeBoxsUDMap = TreeBoxEAND<3, IS_LOOSE_TREE, BaseGeometryType, EntityAdapter>;


  // Dualtree for points
  using StaticDualtreePoint = StaticOrthoTreePointND<1, BaseGeometryType>;

  // Dualtree for bounding boxes
  using StaticDualtreeBox = StaticOrthoTreeBoxND<1, true, BaseGeometryType>;

  // Quadtree for points
  using StaticQuadtreePoint = StaticOrthoTreePointND<2, BaseGeometryType>;

  // Quadtree for bounding boxes
  using StaticQuadtreeBox = StaticOrthoTreeBoxND<2, true, BaseGeometryType>;

  // Octree for points
  using StaticOctreePoint = StaticOrthoTreePointND<3, BaseGeometryType>;

  // Octree for bounding boxes
  using StaticOctreeBox = StaticOrthoTreeBoxND<3, true, BaseGeometryType>;

  // Hexatree for points
  using StaticHexatreePoint = StaticOrthoTreePointND<4, BaseGeometryType>;

  // Hexatree for bounding boxes
  using StaticHexatreeBox = StaticOrthoTreeBoxND<4, true, BaseGeometryType>;


  // Dualtree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using StaticDualtreeBoxs = StaticOrthoTreeBoxND<1, IS_LOOSE_TREE, BaseGeometryType>;

  // Quadtree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using StaticQuadtreeBoxs = StaticOrthoTreeBoxND<2, IS_LOOSE_TREE, BaseGeometryType>;

  // Octree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using StaticOctreeBoxs = StaticOrthoTreeBoxND<3, IS_LOOSE_TREE, BaseGeometryType>;

  // Hexatree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using StaticHexatreeBoxs = StaticOrthoTreeBoxND<4, IS_LOOSE_TREE, BaseGeometryType>;


  // Static OrthoTrees with std::unordered_map

  // std::unordered_map-based Static Dualtree for points
  using StaticDualtreePointMap = StaticOrthoTreePointND<1, BaseGeometryType, false>;

  // std::unordered_map-based Static Quadtree for points
  using StaticQuadtreePointMap = StaticOrthoTreePointND<2, BaseGeometryType, false>;

  // std::unordered_map-based Static Octree for points
  using StaticOctreePointMap = StaticOrthoTreePointND<3, BaseGeometryType, false>;

  // std::unordered_map-based Static Dualtree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using StaticDualtreeBoxsMap = StaticOrthoTreeBoxND<1, IS_LOOSE_TREE, BaseGeometryType, false>;
  using StaticDualtreeBoxMap = StaticOrthoTreeBoxND<1, true, BaseGeometryType, false>;

  // std::unordered_map-based Static Quadtree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using StaticQuadtreeBoxsMap = StaticOrthoTreeBoxND<2, IS_LOOSE_TREE, BaseGeometryType, false>;
  using StaticQuadtreeBoxMap = StaticOrthoTreeBoxND<2, true, BaseGeometryType, false>;
  using StaticQuadreeBoxMap = StaticQuadtreeBoxMap;

  // std::unordered_map-based Static Octree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE>
  using StaticOctreeBoxsMap = StaticOrthoTreeBoxND<3, IS_LOOSE_TREE, BaseGeometryType, false>;
  using StaticOctreeBoxMap = StaticOrthoTreeBoxND<3, true, BaseGeometryType, false>;


  template<
    dim_t DIMENSION_NO,
    typename TScalar = BaseGeometryType,
    typename TEntityAdapter = PointEntitySpanAdapter<PointND<DIMENSION_NO, TScalar>>,
    NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MinPoint>
  using StaticTreePointEAND =
    OrthoTree::StaticOrthoTreeBase<TEntityAdapter, GeneralGeometryAdapterND<DIMENSION_NO, TScalar>, PointConfiguration<NODE_GEOMETRY_STORAGE>>;

  template<
    dim_t DIMENSION_NO,
    bool IS_LOOSE_TREE = true,
    typename TScalar = BaseGeometryType,
    typename TEntityAdapter = BoxEntitySpanAdapter<BoundingBoxND<DIMENSION_NO, TScalar>>,
    NodeGeometryStorage NODE_GEOMETRY_STORAGE = NodeGeometryStorage::MBR>
  using StaticTreeBoxEAND =
    OrthoTree::StaticOrthoTreeBase<TEntityAdapter, GeneralGeometryAdapterND<DIMENSION_NO, TScalar>, BoxConfiguration<IS_LOOSE_TREE, NODE_GEOMETRY_STORAGE>>;


  // User-defined container-based Quadtree for points
  template<typename EntityAdapter>
  using StaticQuadtreePointUDMap = StaticTreePointEAND<2, BaseGeometryType, EntityAdapter>;

  // User-defined container-based Octree for points
  template<typename EntityAdapter>
  using StaticOctreePointUDMap = StaticTreePointEAND<3, BaseGeometryType, EntityAdapter>;

  // User-defined container-based Static Quadtree for bounding boxes
  template<typename EntityAdapter>
  using StaticQuadtreeBoxUDMap = StaticTreeBoxEAND<2, true, BaseGeometryType, EntityAdapter>;
  template<typename EntityAdapter>
  using StaticQuadreeBoxUDMap = StaticQuadtreeBoxUDMap<EntityAdapter>;

  // User-defined container-based Octree for bounding boxes
  template<typename EntityAdapter>
  using StaticOctreeBoxUDMap = StaticTreeBoxEAND<3, true, BaseGeometryType, EntityAdapter>;

  // User-defined container-based Quadtree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE, typename EntityAdapter>
  using StaticQuadtreeBoxsUDMap = StaticTreeBoxEAND<2, IS_LOOSE_TREE, BaseGeometryType, EntityAdapter>;

  // User-defined container-based Octree for bounding boxes with split-depth settings
  template<bool IS_LOOSE_TREE, typename EntityAdapter>
  using StaticOctreeBoxsUDMap = StaticTreeBoxEAND<3, IS_LOOSE_TREE, BaseGeometryType, EntityAdapter>;

  // Managed types

  template<dim_t DIMENSION_NO, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true>
  using OrthoTreePointManagedND = OrthoTreeManaged<OrthoTreePointND<DIMENSION_NO, TScalar, IS_CONTIGUOUS_CONTAINER>>;

  template<dim_t DIMENSION_NO, bool IS_LOOSE_TREE = true, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true>
  using OrthoTreeBoxManagedND = OrthoTreeManaged<OrthoTreeBoxND<DIMENSION_NO, IS_LOOSE_TREE, TScalar, IS_CONTIGUOUS_CONTAINER>>;

  template<dim_t DIMENSION_NO, typename TScalar, typename TEntityContainer>
  using OrthoTreePointManagedNDUD = OrthoTreeManaged<OrthoTreePointNDUD<DIMENSION_NO, TScalar, TEntityContainer>>;

  template<dim_t DIMENSION_NO, bool IS_LOOSE_TREE, typename TScalar, typename TEntityContainer>
  using OrthoTreeBoxManagedNDUD = OrthoTreeManaged<OrthoTreeBoxNDUD<DIMENSION_NO, IS_LOOSE_TREE, TScalar, TEntityContainer>>;

  // Dualtree for points
  using DualtreePointM = OrthoTreePointManagedND<1, BaseGeometryType>;

  // Dualtree for bounding boxes
  template<bool IS_LOOSE_TREE = true>
  using DualtreeBoxMs = OrthoTreeBoxManagedND<1, IS_LOOSE_TREE, BaseGeometryType>;
  using DualtreeBoxM = OrthoTreeBoxManagedND<1, true, BaseGeometryType>;

  // Quadtree for points
  using QuadtreePointM = OrthoTreePointManagedND<2, BaseGeometryType>;

  // Quadtree for bounding boxes
  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxMs = OrthoTreeBoxManagedND<2, IS_LOOSE_TREE, BaseGeometryType>;
  using QuadtreeBoxM = OrthoTreeBoxManagedND<2, true, BaseGeometryType>;

  // Octree for points
  using OctreePointM = OrthoTreePointManagedND<3, BaseGeometryType>;

  // Octree for bounding boxes
  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxMs = OrthoTreeBoxManagedND<3, IS_LOOSE_TREE, BaseGeometryType>;
  using OctreeBoxM = OrthoTreeBoxManagedND<3, true, BaseGeometryType>;

  // Hexatree for points
  using HexatreePointM = OrthoTreePointManagedND<4, BaseGeometryType>;

  // Hexatree for bounding boxes
  template<bool IS_LOOSE_TREE = true>
  using HexatreeBoxMs = OrthoTreeBoxManagedND<4, IS_LOOSE_TREE, BaseGeometryType>;
  using HexatreeBoxM = OrthoTreeBoxManagedND<4, true, BaseGeometryType>;


  // std::unordered_map-based Dualtree for points
  using DualtreePointMapM = OrthoTreePointManagedND<1, BaseGeometryType, false>;

  // std::unordered_map-based Dualtree for bounding boxes
  template<bool IS_LOOSE_TREE = true>
  using DualtreeBoxMapMs = OrthoTreeBoxManagedND<1, IS_LOOSE_TREE, BaseGeometryType, false>;
  using DualtreeBoxMapM = OrthoTreeBoxManagedND<1, true, BaseGeometryType, false>;

  // std::unordered_map-based Quadtree for points
  using QuadtreePointMapM = OrthoTreePointManagedND<2, BaseGeometryType, false>;

  // std::unordered_map-based Quadtree for bounding boxes
  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxMapMs = OrthoTreeBoxManagedND<2, IS_LOOSE_TREE, BaseGeometryType, false>;
  using QuadtreeBoxMapM = OrthoTreeBoxManagedND<2, true, BaseGeometryType, false>;

  // std::unordered_map-based Octree for points
  using OctreePointMapM = OrthoTreePointManagedND<3, BaseGeometryType, false>;

  // std::unordered_map-based Octree for bounding boxes
  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxMapMs = OrthoTreeBoxManagedND<3, IS_LOOSE_TREE, BaseGeometryType, false>;
  using OctreeBoxMapM = OrthoTreeBoxManagedND<3, true, BaseGeometryType, false>;

  // std::unordered_map-based Hexatree for points
  using HexatreePointMapM = OrthoTreePointManagedND<4, BaseGeometryType, false>;

  // std::unordered_map-based Hexatree for bounding boxes
  template<bool IS_LOOSE_TREE = true>
  using HexatreeBoxMapMs = OrthoTreeBoxManagedND<4, IS_LOOSE_TREE, BaseGeometryType, false>;
  using HexatreeBoxMapM = OrthoTreeBoxManagedND<4, true, BaseGeometryType, false>;

  // User-defined container-based Quadtree for points
  template<typename EntityContainer>
  using QuadtreePointUDMapM = OrthoTreePointManagedNDUD<2, BaseGeometryType, EntityContainer>;

  // User-defined container-based Quadtree for bounding boxes
  template<typename EntityContainer, bool IS_LOOSE_TREE = true>
  using QuadtreeBoxUDMapMs = OrthoTreeBoxManagedNDUD<2, IS_LOOSE_TREE, BaseGeometryType, EntityContainer>;
  template<typename EntityContainer>
  using QuadtreeBoxUDMapM = OrthoTreeBoxManagedNDUD<2, true, BaseGeometryType, EntityContainer>;

  // User-defined container-based Octree for points
  template<typename EntityContainer>
  using OctreePointUDMapM = OrthoTreePointManagedNDUD<3, BaseGeometryType, EntityContainer>;

  // User-defined container-based Octree for bounding boxes
  template<typename EntityContainer, bool IS_LOOSE_TREE = true>
  using OctreeBoxUDMapMs = OrthoTreeBoxManagedNDUD<3, IS_LOOSE_TREE, BaseGeometryType, EntityContainer>;
  template<typename EntityContainer>
  using OctreeBoxUDMapM = OrthoTreeBoxManagedNDUD<3, true, BaseGeometryType, EntityContainer>;


  // Static Managed types

  template<dim_t DIMENSION_NO, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true>
  using StaticTreePointManagedND = OrthoTreeManaged<StaticOrthoTreePointND<DIMENSION_NO, TScalar, IS_CONTIGUOUS_CONTAINER>>;

  template<dim_t DIMENSION_NO, bool IS_LOOSE_TREE = true, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true>
  using StaticTreeBoxManagedND = OrthoTreeManaged<StaticOrthoTreeBoxND<DIMENSION_NO, IS_LOOSE_TREE, TScalar, IS_CONTIGUOUS_CONTAINER>>;


  // Static Managed Dualtree for points
  using StaticDualtreePointM = StaticTreePointManagedND<1, BaseGeometryType>;

  // Static Managed Dualtree for bounding boxes
  using StaticDualtreeBoxM = StaticTreeBoxManagedND<1, true, BaseGeometryType>;

  // Static Managed Quadtree for points
  using StaticQuadtreePointM = StaticTreePointManagedND<2, BaseGeometryType>;

  // Static Managed Quadtree for bounding boxes
  using StaticQuadtreeBoxM = StaticTreeBoxManagedND<2, true, BaseGeometryType>;

  // Static Managed Octree for points
  using StaticOctreePointM = StaticTreePointManagedND<3, BaseGeometryType>;

  // Static Managed Octree for bounding boxes
  using StaticOctreeBoxM = StaticTreeBoxManagedND<3, true, BaseGeometryType>;

  // Static Managed Hexatree for points
  using StaticHexatreePointM = StaticTreePointManagedND<4, BaseGeometryType>;

  // Static Managed Hexatree for bounding boxes
  using StaticHexatreeBoxM = StaticTreeBoxManagedND<4, true, BaseGeometryType>;


  // Static Managed std::unordered_map-based Dualtree for points
  using StaticDualtreePointMapM = StaticTreePointManagedND<1, BaseGeometryType, false>;

  // Static Managed std::unordered_map-based Dualtree for bounding boxes
  using StaticDualtreeBoxMapM = StaticTreeBoxManagedND<1, true, BaseGeometryType, false>;

  // Static Managed std::unordered_map-based Quadtree for points
  using StaticQuadtreePointMapM = StaticTreePointManagedND<2, BaseGeometryType, false>;

  // Static Managed std::unordered_map-based Quadtree for bounding boxes
  using StaticQuadtreeBoxMapM = StaticTreeBoxManagedND<2, true, BaseGeometryType, false>;

  // Static Managed std::unordered_map-based Octree for points
  using StaticOctreePointMapM = StaticTreePointManagedND<3, BaseGeometryType, false>;

  // Static Managed std::unordered_map-based Octree for bounding boxes
  using StaticOctreeBoxMapM = StaticTreeBoxManagedND<3, true, BaseGeometryType, false>;

  // Static Managed std::unordered_map-based Hexatree for points
  using StaticHexatreePointMapM = StaticTreePointManagedND<4, BaseGeometryType, false>;

  // Static Managed std::unordered_map-based Hexatree for bounding boxes
  using StaticHexatreeBoxMapM = StaticTreeBoxManagedND<4, true, BaseGeometryType, false>;

} // namespace OrthoTree
#endif // ORTHOTREE__OCTREE_H_INCLUDED


#ifndef ORTHOTREE__BVH_H_INCLUDED
#define ORTHOTREE__BVH_H_INCLUDED

#if defined(ORTHOTREE__USE_PMR) || defined(_MSC_VER)
#ifndef ORTHOTREE__DISABLE_PMR
#define ORTHOTREE_IS_PMR_USED
#endif // !ORTHOTREE__DISABLE_PMR
#endif


namespace OrthoTree
{
  template<int CHILD_NUM_ = 8>
  struct BVHConfiguration
  {
    static constexpr int CHILD_NUM = CHILD_NUM_;
    static constexpr std::size_t DEFAULT_TARGET_ELEMENT_NUM_IN_NODES = 16;

    // SAH bin count. Increasing this value will improve the quality of the BVH but will also increase the creation time.
    static constexpr int SAH_BIN_COUNT = 16;

    // Required by OrthoTreeQueryBase
    static constexpr bool IS_HOMOGENEOUS_GEOMETRY = true;
    static constexpr bool USE_REVERSE_MAPPING = false;
    static constexpr depth_t MAX_ALLOWED_DEPTH_ID = depth_t{ 32 };

    template<typename TKey, typename TValue, typename THash>
    using UMapNodeContainer = std::unordered_map<TKey, TValue, THash>;
    template<typename TKey, typename TValue, typename TComp>
    using MapNodeContainer = std::map<TKey, TValue, TComp>;
  };

  template<typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  class StaticBVHLinearCore
  {
  public: // Public type aliases
    using EA = TEntityAdapter;
    using GA = TGeometryAdapter;
    using CONFIG = TConfiguration;
    using FloatGA = FloatGeometryAdapterOf<GA>;
    using NodeVector = typename FloatGA::Vector;
    using NodeBox = typename FloatGA::Box;

    using NodeID = int;
    using NodeIDCR = NodeID;
    using NodeValue = NodeID;
    using ChildID = NodeID;

    using EntityID = EA::EntityID;
    using EntityGeometry = EA::Geometry;

    using TScalar = typename GA::Scalar;
    using TFloatScalar = typename GA::FloatScalar;
    using TVector = typename GA::Vector;
    using TBox = typename GA::Box;
    using TRay = typename GA::Ray;
    using TPlane = typename GA::Plane;

  private: // Internal type aliases
    using NodeStorage256 = detail::NodeStorage256;
    using NodeStorage65536 = detail::NodeStorage65536;
    using NodeStorageGeneral = detail::NodeStorageGeneral;
    using NodeGeometryData = detail::NodeGeometryData<NodeVector>;

  private: // Data members
    std::variant<NodeStorage256, NodeStorage65536, NodeStorageGeneral> m_nodes;
    std::vector<EntityID> m_entityStorage;
    std::vector<NodeGeometryData> m_nodeGeometry;
    depth_t m_maxDepthNo = 0;
    std::size_t m_maxElementNum = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES;

  private: // Serialization
    static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

    template<typename TArchive, typename TEntityAdapter_, typename TGeometryAdapter_, typename TConfiguration_>
    friend void serialize(TArchive& ar, StaticBVHLinearCore<TEntityAdapter_, TGeometryAdapter_, TConfiguration_>& core);

  public:
    // Default constructor. Requires Create call before usage.
    constexpr StaticBVHLinearCore() = default;

    // Initialize the base octree structure with entity collection
    template<typename TExecMode = SeqExec>
    explicit StaticBVHLinearCore(
      EA::EntityContainerView entities, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {})
    {
      [[maybe_unused]] auto isSuccessfullyInsertedAllElements = Create(entities, maxElementNoInNode, execMode);
      assert(isSuccessfullyInsertedAllElements);
    }

    template<typename TExecMode = SeqExec>
    explicit StaticBVHLinearCore(TExecMode execMode, EA::EntityContainerView entities, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
    {
      [[maybe_unused]] auto isSuccessfullyInsertedAllElements = Create(entities, maxElementNoInNode, execMode);
      assert(isSuccessfullyInsertedAllElements);
    }

  public:
    constexpr depth_t GetMaxDepthID() const noexcept { return m_maxDepthNo == 0 ? INVALID_DEPTH : m_maxDepthNo - 1; }
    constexpr depth_t GetDepthNo() const noexcept { return m_maxDepthNo; }
    constexpr std::size_t GetMaxElementNum() const noexcept { return m_maxElementNum; }

    constexpr TBox GetBox() const noexcept
    {
      if (GetNodeCount() == 0)
        return GA::MakeBox();

      if constexpr (std::is_same_v<GA, FloatGA>)
        return GetNodeBox(GetRootNodeID());
      else
        return detail::ConvertBox<GA, FloatGA>(GetNodeBox(GetRootNodeID()));
    }

    // Node API
#ifdef ORTHOTREE__PUBLIC_NODE_INTERFACE
  public:
#else
  protected:
#endif
    static NodeID GetRootNodeID() noexcept { return 0; }

    constexpr NodeID GetRootNodeValue() const noexcept { return GetRootNodeID(); }

    constexpr NodeID GetNodeValue(NodeID nodeID) const noexcept { return nodeID; }

    constexpr std::size_t GetNodeCount() const noexcept
    {
      return std::visit([&](auto const& nodes) -> std::size_t { return nodes.nodeEntitySegment.size(); }, m_nodes);
    }

    constexpr std::size_t GetNodeEntityCount(NodeValue nodeID) const noexcept
    {
      return std::visit([&](auto const& nodes) -> std::size_t { return static_cast<std::size_t>(nodes.nodeEntitySegment[nodeID].length); }, m_nodes);
    }

    constexpr detail::SequenceView<NodeID> GetNodeChildren(NodeValue nodeID) const noexcept
    {
      return std::visit(
        [nodeID](auto const& nodes) {
          if (nodes.nodeChildSegmentBegins.size() <= 1 || nodeID < 0 || static_cast<std::size_t>(nodeID) >= nodes.nodeChildSegmentBegins.size() - 1)
            return detail::SequenceView<NodeID>(static_cast<NodeID>(0), static_cast<NodeID>(0));

          return detail::SequenceView<NodeID>(
            static_cast<NodeID>(nodes.nodeChildSegmentBegins[nodeID]), static_cast<NodeID>(nodes.nodeChildSegmentBegins[nodeID + 1]));
        },
        m_nodes);
    }

    constexpr std::span<EntityID const> GetNodeEntities(NodeValue nodeID) const noexcept
    {
      return std::visit(
        [this, nodeID](auto const& nodes) {
          auto const [beginID, length] = nodes.nodeEntitySegment[nodeID];
          return std::span<EntityID const>(&m_entityStorage[beginID], length);
        },
        m_nodes);
    }

    constexpr bool IsNodeEntitiesEmpty(NodeValue nodeID) const noexcept
    {
      return std::visit([nodeID](auto const& nodes) { return nodes.nodeEntitySegment[nodeID].length == 0; }, m_nodes);
    }

    constexpr decltype(auto) GetNodeMinPoint(NodeValue nodeID) const noexcept { return m_nodeGeometry[nodeID].minPoint; }

    constexpr decltype(auto) GetNodeSize(NodeValue nodeID) const noexcept { return m_nodeGeometry[nodeID].size; }

    constexpr NodeBox GetNodeBox(NodeValue nodeID) const noexcept
    {
      auto const& [minPoint, size] = m_nodeGeometry[nodeID];
      return FloatGA::MakeBox(minPoint, FloatGA::Add(minPoint, size));
    }

  private:
    static constexpr int CHILD_NUM = CONFIG::CHILD_NUM;

    struct EntityBuildData
    {
      EntityID entityID;
      NodeVector center;
      NodeBox box;
    };

    // Evaluate SAH cost for splitting along a given axis at a given position
    // Returns the cost = leftArea * leftCount + rightArea * rightCount
    struct SplitCandidate
    {
      TFloatScalar cost = std::numeric_limits<TFloatScalar>::max();
      TFloatScalar splitPos = {};
      dim_t axis = 0;
    };

    template<typename TExecMode = SeqExec>
    static SplitCandidate FindBestSplitAxis(std::span<EntityBuildData const> entities, [[maybe_unused]] TExecMode execMode = {}) noexcept
    {
      using Geometry = TFloatScalar;

      struct Bin
      {
        uint32_t count = 0;
        NodeBox bounds;
      };

      SplitCandidate best;

      for (dim_t dimID = 0; dimID < GA::DIMENSION_NO; ++dimID)
      {
        // Find bounds of centers along this axis
        Geometry boundsMin = std::numeric_limits<Geometry>::max();
        Geometry boundsMax = std::numeric_limits<Geometry>::lowest();
        for (auto const& ed : entities)
        {
          auto const c = FloatGA::GetPointC(ed.center, dimID);
          boundsMin = std::min(boundsMin, c);
          boundsMax = std::max(boundsMax, c);
        }

        if (boundsMax - boundsMin < std::numeric_limits<Geometry>::epsilon())
          continue;

        // Populate bins
        std::array<Bin, CONFIG::SAH_BIN_COUNT> bins;
        for (auto& b : bins)
        {
          b.count = 0;
          b.bounds = FloatGA::MakeBoxInverted();
        }

        Geometry const scale = Geometry(CONFIG::SAH_BIN_COUNT) / (boundsMax - boundsMin);
        for (auto const& ed : entities)
        {
          auto const rawIdx = (FloatGA::GetPointC(ed.center, dimID) - boundsMin) * scale;
          int binIdx = 0;
          if (rawIdx >= Geometry(CONFIG::SAH_BIN_COUNT - 1))
            binIdx = CONFIG::SAH_BIN_COUNT - 1;
          else if (rawIdx > Geometry(0))
            binIdx = static_cast<int>(rawIdx);

          ++bins[binIdx].count;
          FloatGA::UniteBoxes(bins[binIdx].bounds, ed.box);
        }

        // Sweep from left and right to compute prefix areas and counts
        std::array<Geometry, CONFIG::SAH_BIN_COUNT - 1> leftArea, rightArea;
        std::array<uint32_t, CONFIG::SAH_BIN_COUNT - 1> leftCount, rightCount;

        {
          NodeBox leftBox = FloatGA::MakeBoxInverted();
          uint32_t leftSum = 0;
          for (int i = 0; i < CONFIG::SAH_BIN_COUNT - 1; ++i)
          {
            leftSum += bins[i].count;
            leftCount[i] = leftSum;
            if (bins[i].count > 0)
              FloatGA::UniteBoxes(leftBox, bins[i].bounds);
            leftArea[i] = leftSum > 0 ? FloatGA::GetBoxSurfaceArea(leftBox) : Geometry(0);
          }
        }
        {
          NodeBox rightBox = FloatGA::MakeBoxInverted();
          uint32_t rightSum = 0;
          for (int i = CONFIG::SAH_BIN_COUNT - 1; i > 0; --i)
          {
            rightSum += bins[i].count;
            rightCount[i - 1] = rightSum;
            if (bins[i].count > 0)
              FloatGA::UniteBoxes(rightBox, bins[i].bounds);
            rightArea[i - 1] = rightSum > 0 ? FloatGA::GetBoxSurfaceArea(rightBox) : Geometry(0);
          }
        }

        // Evaluate SAH cost for each split plane
        Geometry const binWidth = (boundsMax - boundsMin) / Geometry(CONFIG::SAH_BIN_COUNT);
        for (int i = 0; i < CONFIG::SAH_BIN_COUNT - 1; ++i)
        {
          if (leftCount[i] == 0 || rightCount[i] == 0)
            continue;

          Geometry cost = leftCount[i] * leftArea[i] + rightCount[i] * rightArea[i];
          if (cost < best.cost)
          {
            best.cost = cost;
            best.splitPos = boundsMin + binWidth * Geometry(i + 1);
            best.axis = dimID;
          }
        }
      }

      return best;
    }


    constexpr NodeID CreateBVHNode(uint8_t depthID, storage_index_t nodeEntityBeginID, storage_index_t nodeEntityCount, uint32_t childNodeCount)
    {
      auto const nodeID = static_cast<NodeID>(GetNodeCount());

      m_maxDepthNo = std::max<depth_t>(m_maxDepthNo, depthID + 1);

      std::visit(
        [&](auto& nodes) {
          using NodeStorage = std::decay_t<decltype(nodes)>;
          using EntitySegment = typename NodeStorage::EntitySegment;

          nodes.nodeEntitySegment.emplace_back(
            static_cast<typename EntitySegment::Begin>(nodeEntityBeginID), static_cast<typename EntitySegment::Length>(nodeEntityCount));

          // If there are no child nodes, we can skip storing child segment begin index for this node.
          if (childNodeCount == 0)
            return;

          nodes.nodeChildSegmentBegins.resize(nodeID + 2, nodes.nodeChildSegmentBegins.back());
          nodes.nodeChildSegmentBegins.back() += static_cast<typename NodeStorage::NodeSegmentIndex>(childNodeCount);
        },
        m_nodes);

      m_nodeGeometry.push_back({});

      return nodeID;
    }


    template<typename TExecMode = SeqExec>
    void BuildBVH(
      std::vector<EntityBuildData>& buildData,
      [[maybe_unused]] EA::EntityContainerView entities,
      uint8_t maxDepthID,
      std::size_t maxElementNoInNode,
      std::vector<uint8_t>& nodeDepthIDs,
      TExecMode execMode = {}) noexcept
    {
      struct NodeProcessingData
      {
        storage_index_t beginID;
        storage_index_t length;
        uint8_t depthID;
      };

      if constexpr (std::is_same_v<TExecMode, SeqExec>)
      {
        std::queue<NodeProcessingData> q;
        q.push({ 0, static_cast<storage_index_t>(buildData.size()), 0 });

        while (!q.empty())
        {
          auto const r = q.front();
          q.pop();

          if (r.length <= maxElementNoInNode || r.depthID >= maxDepthID)
          {
            nodeDepthIDs.push_back(r.depthID);
            CreateBVHNode(r.depthID, r.beginID, r.length, 0);
            continue;
          }

          struct SubRange
          {
            storage_index_t beginID;
            storage_index_t length;
          };
          std::array<SubRange, CHILD_NUM> subRanges;
          subRanges[0] = { r.beginID, r.length };
          int rangeCount = 1;

          while (rangeCount < CHILD_NUM)
          {
            int bestIdx = 0;
            for (int k = 1; k < rangeCount; ++k)
              if (subRanges[k].length > subRanges[bestIdx].length)
                bestIdx = k;

            auto& sub = subRanges[bestIdx];
            if (sub.length <= 1)
              break;

            auto subSpan = std::span<EntityBuildData>(buildData.data() + sub.beginID, sub.length);
            auto split = FindBestSplitAxis(subSpan, SeqExec{});
            if (split.cost >= std::numeric_limits<TFloatScalar>::max())
              break;

            auto partIt =
              std::partition(subSpan.begin(), subSpan.end(), [&](auto const& ed) { return FloatGA::GetPointC(ed.center, split.axis) < split.splitPos; });
            storage_index_t leftCount = static_cast<storage_index_t>(partIt - subSpan.begin());
            leftCount = std::clamp<storage_index_t>(leftCount, 1, sub.length - 1);

            storage_index_t origBegin = sub.beginID;
            storage_index_t origLength = sub.length;
            sub = { origBegin, leftCount };
            subRanges[rangeCount] = { origBegin + leftCount, origLength - leftCount };
            ++rangeCount;
          }

          if (rangeCount == 1)
          {
            nodeDepthIDs.push_back(r.depthID);
            CreateBVHNode(r.depthID, r.beginID, r.length, 0);
          }
          else
          {
            std::sort(subRanges.begin(), subRanges.begin() + rangeCount, [](auto const& a, auto const& b) { return a.beginID < b.beginID; });
            nodeDepthIDs.push_back(r.depthID);
            CreateBVHNode(r.depthID, r.beginID, 0, static_cast<uint32_t>(rangeCount));
            for (int i = 0; i < rangeCount; ++i)
              q.push({ subRanges[i].beginID, subRanges[i].length, static_cast<uint8_t>(r.depthID + 1) });
          }
        }
      }
      else
      {
        std::vector<NodeProcessingData> currentLevel;
        currentLevel.push_back({ 0, static_cast<storage_index_t>(buildData.size()), 0 });

        while (!currentLevel.empty())
        {
          struct SubRange
          {
            storage_index_t beginID;
            storage_index_t length;
          };
          struct SplitResult
          {
            std::array<SubRange, CHILD_NUM> subRanges;
            int rangeCount = 1;
            bool isLeaf = false;
          };

          std::vector<SplitResult> results(currentLevel.size());

          ORTHOTREE_EXEC_POL_DEF(epl);
          auto const indices = detail::SequenceView<std::size_t>(0, currentLevel.size());
          std::for_each(ORTHOTREE_EXEC_POL_ADD(epl) indices.begin(), indices.end(), [&](std::size_t i) {
            auto const& r = currentLevel[i];
            auto& res = results[i];

            if (r.length <= maxElementNoInNode || r.depthID >= maxDepthID)
            {
              res.isLeaf = true;
              return;
            }

            res.subRanges[0] = { r.beginID, r.length };
            while (res.rangeCount < CHILD_NUM)
            {
              int bestIdx = 0;
              for (int k = 1; k < res.rangeCount; ++k)
                if (res.subRanges[k].length > res.subRanges[bestIdx].length)
                  bestIdx = k;

              auto& sub = res.subRanges[bestIdx];
              if (sub.length <= 1)
                break;

              auto subSpan = std::span<EntityBuildData>(buildData.data() + sub.beginID, sub.length);
              auto split = FindBestSplitAxis(subSpan, execMode);
              if (split.cost >= std::numeric_limits<TFloatScalar>::max())
                break;

              auto partIt = std::partition(subSpan.begin(), subSpan.end(), [&](auto const& ed) {
                return FloatGA::GetPointC(ed.center, split.axis) < split.splitPos;
              });
              storage_index_t leftCount = static_cast<storage_index_t>(partIt - subSpan.begin());
              leftCount = std::clamp<storage_index_t>(leftCount, 1, sub.length - 1);

              storage_index_t origBegin = sub.beginID;
              storage_index_t origLength = sub.length;
              sub = { origBegin, leftCount };
              res.subRanges[res.rangeCount] = { origBegin + leftCount, origLength - leftCount };
              ++res.rangeCount;
            }

            if (res.rangeCount == 1)
            {
              res.isLeaf = true;
            }
            else
            {
              std::sort(res.subRanges.begin(), res.subRanges.begin() + res.rangeCount, [](auto const& a, auto const& b) {
                return a.beginID < b.beginID;
              });
            }
          });

          std::vector<NodeProcessingData> nextLevel;
          for (std::size_t i = 0; i < currentLevel.size(); ++i)
          {
            auto const& r = currentLevel[i];
            auto const& res = results[i];
            if (res.isLeaf)
            {
              nodeDepthIDs.push_back(r.depthID);
              CreateBVHNode(r.depthID, r.beginID, r.length, 0);
            }
            else
            {
              nodeDepthIDs.push_back(r.depthID);
              CreateBVHNode(r.depthID, r.beginID, 0, static_cast<uint32_t>(res.rangeCount));
              for (int j = 0; j < res.rangeCount; ++j)
                nextLevel.push_back({ res.subRanges[j].beginID, res.subRanges[j].length, static_cast<uint8_t>(r.depthID + 1) });
            }
          }
          currentLevel = std::move(nextLevel);
        }
      }
    }


    template<typename TExecMode = SeqExec>
    void InitializeNodeGeometryBVH(EA::EntityContainerView entities, std::vector<uint8_t>& nodeDepthIDs, TExecMode execMode = {})
    {
      auto const nodeCount = static_cast<uint32_t>(GetNodeCount());
      if (nodeCount == 0)
        return;

      // Group nodes by depth for safe parallel/iterative bottom-up processing
      auto const maxDepth = GetMaxDepthID();
      std::vector<std::vector<uint32_t>> nodesAtDepth(maxDepth + 1);
      for (uint32_t i = 0; i < nodeCount; ++i)
        nodesAtDepth[nodeDepthIDs[i]].push_back(i);

      auto const processNode = [&](uint32_t nodeID) {
        auto nodeBox = FloatGA::MakeBoxInverted();

        std::visit(
          [&](auto const& nodes) {
            auto const [entityBeginID, entityLength] = nodes.nodeEntitySegment[nodeID];
            for (storage_index_t j = entityBeginID, endID = static_cast<storage_index_t>(entityBeginID) + entityLength; j < endID; ++j)
              detail::UniteInBox<FloatGA, GA>(nodeBox, EA::GetGeometry(entities, m_entityStorage[j]));

            if (nodes.nodeChildSegmentBegins.size() <= static_cast<size_t>(nodeID) + 1)
              return;

            auto const childBeginNodeID = nodes.nodeChildSegmentBegins[nodeID];
            auto const childEndNodeID = nodes.nodeChildSegmentBegins[nodeID + 1];
            for (auto childID = childBeginNodeID; childID < childEndNodeID; ++childID)
              FloatGA::UniteBoxes(nodeBox, GetNodeBox(childID));
          },
          m_nodes);

        m_nodeGeometry[nodeID] = { FloatGA::GetBoxMinPoint(nodeBox), FloatGA::GetBoxSize(nodeBox) };
      };

      // Process depths bottom-up
      for (int d = static_cast<int>(maxDepth); d >= 0; --d)
      {
        auto const& currentLevelNodes = nodesAtDepth[d];
        if (currentLevelNodes.empty())
          continue;

        ORTHOTREE_EXEC_POL_DEF(ep);
        std::for_each(ORTHOTREE_EXEC_POL_ADD(ep) currentLevelNodes.begin(), currentLevelNodes.end(), processNode);
      }
    }

    template<typename TNodeStorage>
    static constexpr bool IsFit(std::size_t entityCount, std::size_t maxNodeCount) noexcept
    {
      return maxNodeCount < std::numeric_limits<typename TNodeStorage::NodeSegmentIndex>::max() &&
             entityCount < std::numeric_limits<typename TNodeStorage::EntitySegment::Begin>::max() &&
             entityCount < std::numeric_limits<typename TNodeStorage::EntitySegment::Length>::max();
    }

  public:
    template<typename TExecMode = SeqExec>
    bool Create(EA::EntityContainerView entities, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {})
    {
      ORTHOTREE_CRASH_IF(maxElementNoInNode == 0, "maxElementNoInNode must be larger than 0.");

      m_nodes = NodeStorage256{};
      m_entityStorage.clear();
      m_nodeGeometry.clear();
      m_maxElementNum = maxElementNoInNode;
      m_maxDepthNo = 0;

      auto const entityCount = entities.size();
      if (entityCount == 0)
        return true;

      // Estimate max depth: log_{CHILD_NUM}(entityCount / maxElementNoInNode)
      auto const maxDepthID = [&]() -> uint8_t {
        if (entityCount <= maxElementNoInNode)
          return 1;
        auto const nLeaf = static_cast<double>(entityCount) / static_cast<double>(maxElementNoInNode);
        auto const logBase = std::log2(nLeaf) / std::log2(static_cast<double>(CHILD_NUM));
        return static_cast<uint8_t>(std::clamp(static_cast<int>(std::ceil(logBase)), 2, static_cast<int>(CONFIG::MAX_ALLOWED_DEPTH_ID)));
      }();

      // Build entity center data and populate entity storage
      auto buildData = std::vector<EntityBuildData>(entityCount);
      m_entityStorage.resize(entityCount);

      ORTHOTREE_EXEC_POL_DEF(epb);
      detail::zip_view buildDataAndStorageZip(buildData, m_entityStorage);
      std::transform(ORTHOTREE_EXEC_POL_ADD(epb) entities.begin(), entities.end(), buildDataAndStorageZip.begin(), [&](auto const& entity) {
        auto const entityID = EA::GetEntityID(entities, entity);
        auto const& geometry = EA::GetGeometry(entity);

        auto const entityBox = detail::ConvertEntityToBox<FloatGA, GA>(geometry);
        NodeVector center = FloatGA::MakePoint();
        if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
          center = FloatGA::GetBoxCenter(entityBox);
        else // Point
          center = detail::ConvertPoint<FloatGA, GA>(geometry);

        return std::make_pair(EntityBuildData{ entityID, center, entityBox }, entityID);
      });

      // Initialize node storage variant using worst-case node bound
      auto const maxNodeCount = entityCount * 2;
      auto const estimatedNodeCount = std::max<std::size_t>(16, entityCount / std::max<std::size_t>(1, maxElementNoInNode) * 4);
      if (IsFit<NodeStorage256>(entityCount, maxNodeCount))
        m_nodes = NodeStorage256{ .nodeChildSegmentBegins = { 1 }, .nodeEntitySegment = {} };
      else if (IsFit<NodeStorage65536>(entityCount, maxNodeCount))
        m_nodes = NodeStorage65536{ .nodeChildSegmentBegins = { 1 }, .nodeEntitySegment = {} };
      else
        m_nodes = NodeStorageGeneral{ .nodeChildSegmentBegins = { 1 }, .nodeEntitySegment = {} };

      // Reserve space to avoid reallocations and appease compiler warnings
      std::vector<uint8_t> nodeDepthIDs;
      nodeDepthIDs.reserve(estimatedNodeCount);
      m_nodeGeometry.reserve(estimatedNodeCount);

      std::visit(
        [&](auto& nodes) {
          nodes.nodeEntitySegment.reserve(estimatedNodeCount);
          nodes.nodeChildSegmentBegins.reserve(estimatedNodeCount + 1);
        },
        m_nodes);

      // Build the BVH
      BuildBVH(buildData, entities, maxDepthID, maxElementNoInNode, nodeDepthIDs, execMode);

      // Write back entity IDs in the final sorted order
      ORTHOTREE_EXEC_POL_DEF(epw);
      std::transform(ORTHOTREE_EXEC_POL_ADD(epw) buildData.begin(), buildData.end(), m_entityStorage.begin(), [](auto const& ed) {
        return ed.entityID;
      });

      // Initialize node geometry (MBR) bottom-up
      InitializeNodeGeometryBVH(entities, nodeDepthIDs, execMode);

      return true;
    }

    template<typename TExecMode = SeqExec>
    static bool Create(
      StaticBVHLinearCore& tree,
      EA::EntityContainerView entities,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
    {
      return tree.Create<TExecMode>(entities, maxElementNoInNode, execMode);
    }


    static constexpr bool AreChildNodesOverlapping() noexcept { return true; }

  protected:
    auto const& GetEntityStorage() const noexcept { return m_entityStorage; }
  };
} // namespace OrthoTree


namespace OrthoTree
{
  template<typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  using StaticBVHLinearBase = OrthoTreeQueryBase<StaticBVHLinearCore<TEntityAdapter, TGeometryAdapter, TConfiguration>>;

  template<dim_t DIMENSION_NO, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true, int CHILD_NUM = 2>
  using StaticBVHPointND = StaticBVHLinearBase<
    std::conditional_t<IS_CONTIGUOUS_CONTAINER, PointEntitySpanAdapter<PointND<DIMENSION_NO, TScalar>>, PointEntityMapAdapter<PointND<DIMENSION_NO, TScalar>>>,
    GeneralGeometryAdapterND<DIMENSION_NO, TScalar>,
    BVHConfiguration<CHILD_NUM>>;

  template<dim_t DIMENSION_NO, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true, int CHILD_NUM = 2>
  using StaticBVHBoxND = StaticBVHLinearBase<
    std::conditional_t<IS_CONTIGUOUS_CONTAINER, BoxEntitySpanAdapter<BoundingBoxND<DIMENSION_NO, TScalar>>, BoxEntityMapAdapter<BoundingBoxND<DIMENSION_NO, TScalar>>>,
    GeneralGeometryAdapterND<DIMENSION_NO, TScalar>,
    BVHConfiguration<CHILD_NUM>>;

  // BVH for points
  using StaticBVHPoint1D = StaticBVHPointND<1, BaseGeometryType>;
  using StaticBVHPoint2D = StaticBVHPointND<2, BaseGeometryType>;
  using StaticBVHPoint3D = StaticBVHPointND<3, BaseGeometryType>;
  using StaticBVHPoint4D = StaticBVHPointND<4, BaseGeometryType>;

  // BVH for bounding boxes
  using StaticBVHBox1D = StaticBVHBoxND<1, BaseGeometryType>;
  using StaticBVHBox2D = StaticBVHBoxND<2, BaseGeometryType>;
  using StaticBVHBox3D = StaticBVHBoxND<3, BaseGeometryType>;
  using StaticBVHBox4D = StaticBVHBoxND<4, BaseGeometryType>;

  // BVH with unordered_map entities
  using StaticBVHPointMap1D = StaticBVHPointND<1, BaseGeometryType, false>;
  using StaticBVHPointMap2D = StaticBVHPointND<2, BaseGeometryType, false>;
  using StaticBVHPointMap3D = StaticBVHPointND<3, BaseGeometryType, false>;
  using StaticBVHPointMap4D = StaticBVHPointND<4, BaseGeometryType, false>;
  using StaticBVHBoxMap1D = StaticBVHBoxND<1, BaseGeometryType, false>;
  using StaticBVHBoxMap2D = StaticBVHBoxND<2, BaseGeometryType, false>;
  using StaticBVHBoxMap3D = StaticBVHBoxND<3, BaseGeometryType, false>;
  using StaticBVHBoxMap4D = StaticBVHBoxND<4, BaseGeometryType, false>;

  template<dim_t DIMENSION_NO, int CHILD_NUM = 8>
  using StaticBVHNPointND = StaticBVHPointND<DIMENSION_NO, BaseGeometryType, true, CHILD_NUM>;
  template<dim_t DIMENSION_NO, int CHILD_NUM = 8>
  using StaticBVHNBoxND = StaticBVHBoxND<DIMENSION_NO, BaseGeometryType, true, CHILD_NUM>;

  template<dim_t DIMENSION_NO, int CHILD_NUM = 8>
  using StaticBVHNPointMapND = StaticBVHPointND<DIMENSION_NO, BaseGeometryType, false, CHILD_NUM>;
  template<dim_t DIMENSION_NO, int CHILD_NUM = 8>
  using StaticBVHNBoxMapND = StaticBVHBoxND<DIMENSION_NO, BaseGeometryType, false, CHILD_NUM>;

  // Managed types

  template<dim_t DIMENSION_NO, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true, int CHILD_NUM = 2>
  using StaticBVHPointManagedND = OrthoTreeManaged<StaticBVHPointND<DIMENSION_NO, TScalar, IS_CONTIGUOUS_CONTAINER, CHILD_NUM>>;

  template<dim_t DIMENSION_NO, typename TScalar = BaseGeometryType, bool IS_CONTIGUOUS_CONTAINER = true, int CHILD_NUM = 2>
  using StaticBVHBoxManagedND = OrthoTreeManaged<StaticBVHBoxND<DIMENSION_NO, TScalar, IS_CONTIGUOUS_CONTAINER, CHILD_NUM>>;

  // BVH for points
  using StaticBVHPoint1DM = StaticBVHPointManagedND<1, BaseGeometryType>;
  using StaticBVHPoint2DM = StaticBVHPointManagedND<2, BaseGeometryType>;
  using StaticBVHPoint3DM = StaticBVHPointManagedND<3, BaseGeometryType>;
  using StaticBVHPoint4DM = StaticBVHPointManagedND<4, BaseGeometryType>;

  // BVH for bounding boxes
  using StaticBVHBox1DM = StaticBVHBoxManagedND<1, BaseGeometryType>;
  using StaticBVHBox2DM = StaticBVHBoxManagedND<2, BaseGeometryType>;
  using StaticBVHBox3DM = StaticBVHBoxManagedND<3, BaseGeometryType>;
  using StaticBVHBox4DM = StaticBVHBoxManagedND<4, BaseGeometryType>;

  // BVH with unordered_map entities
  using StaticBVHPointMap1DM = StaticBVHPointManagedND<1, BaseGeometryType, false>;
  using StaticBVHPointMap2DM = StaticBVHPointManagedND<2, BaseGeometryType, false>;
  using StaticBVHPointMap3DM = StaticBVHPointManagedND<3, BaseGeometryType, false>;
  using StaticBVHPointMap4DM = StaticBVHPointManagedND<4, BaseGeometryType, false>;
  using StaticBVHBoxMap1DM = StaticBVHBoxManagedND<1, BaseGeometryType, false>;
  using StaticBVHBoxMap2DM = StaticBVHBoxManagedND<2, BaseGeometryType, false>;
  using StaticBVHBoxMap3DM = StaticBVHBoxManagedND<3, BaseGeometryType, false>;
  using StaticBVHBoxMap4DM = StaticBVHBoxManagedND<4, BaseGeometryType, false>;

  // N-ary BVH Managed
  template<dim_t DIMENSION_NO, int CHILD_NUM = 8>
  using StaticBVHNPointManagedND = StaticBVHPointManagedND<DIMENSION_NO, BaseGeometryType, true, CHILD_NUM>;
  template<dim_t DIMENSION_NO, int CHILD_NUM = 8>
  using StaticBVHNBoxManagedND = StaticBVHBoxManagedND<DIMENSION_NO, BaseGeometryType, true, CHILD_NUM>;

  template<dim_t DIMENSION_NO, int CHILD_NUM = 8>
  using StaticBVHNPointMapManagedND = StaticBVHPointManagedND<DIMENSION_NO, BaseGeometryType, false, CHILD_NUM>;
  template<dim_t DIMENSION_NO, int CHILD_NUM = 8>
  using StaticBVHNBoxMapManagedND = StaticBVHBoxManagedND<DIMENSION_NO, BaseGeometryType, false, CHILD_NUM>;
} // namespace OrthoTree
#endif // ORTHOTREE__BVH_H_INCLUDED


#ifndef ORTHOTREE_SERIALIZATION_H
#define ORTHOTREE_SERIALIZATION_H

#if defined(ORTHOTREE__USE_PMR) || defined(_MSC_VER)
#ifndef ORTHOTREE__DISABLE_PMR
#define ORTHOTREE_IS_PMR_USED
#endif // !ORTHOTREE__DISABLE_PMR
#endif


// Components

namespace OrthoTree
{
  // --- Non-Intrusive Serialization Functions for Geometry Types ---

  // BoundingBoxND
  template<typename TArchive, dim_t DIM, typename T>
  void serialize(TArchive& ar, BoundingBoxND<DIM, T>& box)
  {
    ar& ORTHOTREE_NVP_M(box, Min);
    ar& ORTHOTREE_NVP_M(box, Max);
  }

  // RayND
  template<typename TArchive, dim_t DIM, typename T>
  void serialize(TArchive& ar, RayND<DIM, T>& ray)
  {
    ar& ORTHOTREE_NVP_M(ray, Origin);
    ar& ORTHOTREE_NVP_M(ray, Direction);
  }

  // PlaneND
  template<typename TArchive, dim_t DIM, typename T>
  void serialize(TArchive& ar, PlaneND<DIM, T>& plane)
  {
    ar& ORTHOTREE_NVP_M(plane, OrigoDistance);
    ar& ORTHOTREE_NVP_M(plane, Normal);
  }


  // --- Internal Type Serialization ---
  namespace detail
  {
    template<typename TArchive, typename TVector>
    void serialize(TArchive& ar, BoundingBoxMinPointAndSize<TVector>& box)
    {
      ar& ORTHOTREE_NVP_M(box, minPoint);
      ar& ORTHOTREE_NVP_M(box, size);
    }


    template<typename TArchive, typename TBegin, typename TLength>
    void serialize(TArchive& ar, Segment<TBegin, TLength>& segment)
    {
      ar& ORTHOTREE_NVP_M(segment, begin);
      ar& ORTHOTREE_NVP_M(segment, length);
    }

    template<typename TArchive>
    void serialize(TArchive& ar, NodeStorage256& storage)
    {
      ar& ORTHOTREE_NVP_M(storage, nodeChildSegmentBegins);
      ar& ORTHOTREE_NVP_M(storage, nodeEntitySegment);
    }

    template<typename TArchive>
    void serialize(TArchive& ar, NodeStorage65536& storage)
    {
      ar& ORTHOTREE_NVP_M(storage, nodeChildSegmentBegins);
      ar& ORTHOTREE_NVP_M(storage, nodeEntitySegment);
    }

    template<typename TArchive>
    void serialize(TArchive& ar, NodeStorageGeneral& storage)
    {
      ar& ORTHOTREE_NVP_M(storage, nodeChildSegmentBegins);
      ar& ORTHOTREE_NVP_M(storage, nodeEntitySegment);
    }

    template<typename TArchive, typename TVector>
    void serialize(TArchive& ar, NodeGeometryData<TVector>& data)
    {
      ar& ORTHOTREE_NVP_M(data, minPoint);
      ar& ORTHOTREE_NVP_M(data, size);
    }

    template<typename TArchive, typename T, std::size_t N>
    void serialize(TArchive& ar, detail::inplace_vector<T, N>& val)
    {
      serialized_size_t size = static_cast<serialized_size_t>(val.size());
      ar& OrthoTree::make_size_tag(size);
      if (OrthoTree::is_loading_archive(ar))
      {
        if (size > N)
          throw std::runtime_error("detail::inplace_vector capacity exceeded during deserialization");
        val.clear();
        for (std::size_t i = 0; i < size; ++i)
        {
          val.push_back(load_construct<TArchive, T>::load(ar));
        }
      }
      else
      {
        for (auto& item : val)
          ar & item;
      }
    }


    template<typename TArchive, typename GA, bool ALLOW_OUT, double LOOSE, depth_t MAX_DP>
    void serialize(TArchive& ar, MortonGridSpaceIndexing<GA, ALLOW_OUT, LOOSE, MAX_DP>& si)
    {
      ar& ORTHOTREE_NVP_M(si, m_grid);
      ar& ORTHOTREE_NVP_M(si, m_maxDepthID);
    }

    template<typename TFloatGA>
    inline constexpr bool IsCanonicalVectorV =
      std::is_same_v<typename TFloatGA::Vector, std::array<typename TFloatGA::FloatScalar, TFloatGA::DIMENSION_NO>>;

    template<typename TFloatGA>
    inline constexpr bool IsCanonicalBoxV =
      std::is_same_v<typename TFloatGA::Box, BoundingBoxND<TFloatGA::DIMENSION_NO, typename TFloatGA::FloatScalar>>;

    template<typename TFloatGA>
    constexpr std::array<typename TFloatGA::FloatScalar, TFloatGA::DIMENSION_NO> ConvertVectorToCanonical(typename TFloatGA::Vector const& point) noexcept
    {
      std::array<typename TFloatGA::FloatScalar, TFloatGA::DIMENSION_NO> out{};
      for (dim_t d = 0; d < TFloatGA::DIMENSION_NO; ++d)
        out[d] = TFloatGA::GetPointC(point, d);
      return out;
    }

    template<typename TFloatGA>
    constexpr typename TFloatGA::Vector ConvertCanonicalToVector(std::array<typename TFloatGA::FloatScalar, TFloatGA::DIMENSION_NO> const& arr) noexcept
    {
      auto out = TFloatGA::MakePoint();
      for (dim_t d = 0; d < TFloatGA::DIMENSION_NO; ++d)
        TFloatGA::SetPointC(out, d, arr[d]);
      return out;
    }

    template<typename TFloatGA>
    constexpr BoundingBoxND<TFloatGA::DIMENSION_NO, typename TFloatGA::FloatScalar> ConvertBoxToCanonical(typename TFloatGA::Box const& box) noexcept
    {
      BoundingBoxND<TFloatGA::DIMENSION_NO, typename TFloatGA::FloatScalar> out{};
      for (dim_t d = 0; d < TFloatGA::DIMENSION_NO; ++d)
      {
        out.Min[d] = TFloatGA::GetBoxMinC(box, d);
        out.Max[d] = TFloatGA::GetBoxMaxC(box, d);
      }
      return out;
    }

    template<typename TFloatGA>
    constexpr typename TFloatGA::Box ConvertCanonicalToBox(BoundingBoxND<TFloatGA::DIMENSION_NO, typename TFloatGA::FloatScalar> const& box) noexcept
    {
      auto out = TFloatGA::MakeBox();
      for (dim_t d = 0; d < TFloatGA::DIMENSION_NO; ++d)
      {
        TFloatGA::SetBoxMinC(out, d, box.Min[d]);
        TFloatGA::SetBoxMaxC(out, d, box.Max[d]);
      }
      return out;
    }

    template<typename TFloatGA, template<typename> class TBoxMinSize>
    constexpr TBoxMinSize<std::array<typename TFloatGA::FloatScalar, TFloatGA::DIMENSION_NO>> ConvertMinSizeToCanonical(
      TBoxMinSize<typename TFloatGA::Vector> const& geom) noexcept
    {
      return { ConvertVectorToCanonical<TFloatGA>(geom.minPoint), ConvertVectorToCanonical<TFloatGA>(geom.size) };
    }

    template<typename TFloatGA, template<typename> class TBoxMinSize>
    constexpr TBoxMinSize<typename TFloatGA::Vector> ConvertCanonicalToMinSize(
      TBoxMinSize<std::array<typename TFloatGA::FloatScalar, TFloatGA::DIMENSION_NO>> const& geom) noexcept
    {
      return { ConvertCanonicalToVector<TFloatGA>(geom.minPoint), ConvertCanonicalToVector<TFloatGA>(geom.size) };
    }

    template<typename TFloatGA, typename TArchive, typename TBox>
    void serializeAdapterBox(TArchive& ar, char const* name, TBox& box)
    {
      if constexpr (IsCanonicalBoxV<TFloatGA>)
      {
        ar& OrthoTree::make_nvp(name, box);
      }
      else
      {
        auto canonical = OrthoTree::is_loading_archive(ar) ? BoundingBoxND<TFloatGA::DIMENSION_NO, typename TFloatGA::FloatScalar>{}
                                                           : ConvertBoxToCanonical<TFloatGA>(box);
        ar& OrthoTree::make_nvp(name, canonical);
        if (OrthoTree::is_loading_archive(ar))
          box = ConvertCanonicalToBox<TFloatGA>(canonical);
      }
    }

    template<typename TFloatGA, typename TArchive, typename TGeom>
    void serializeAdapterGeometry(TArchive& ar, char const* name, TGeom& geom)
    {
      if constexpr (std::is_same_v<TGeom, std::monostate> || IsCanonicalVectorV<TFloatGA>)
      {
        ar& OrthoTree::make_nvp(name, geom);
      }
      else if constexpr (std::is_same_v<TGeom, typename TFloatGA::Vector>)
      {
        auto canonical = OrthoTree::is_loading_archive(ar) ? std::array<typename TFloatGA::FloatScalar, TFloatGA::DIMENSION_NO>{}
                                                           : ConvertVectorToCanonical<TFloatGA>(geom);
        ar& OrthoTree::make_nvp(name, canonical);
        if (OrthoTree::is_loading_archive(ar))
          geom = ConvertCanonicalToVector<TFloatGA>(canonical);
      }
      else
      {
        auto canonical =
          OrthoTree::is_loading_archive(ar) ? decltype(ConvertMinSizeToCanonical<TFloatGA>(geom)){} : ConvertMinSizeToCanonical<TFloatGA>(geom);
        ar& OrthoTree::make_nvp(name, canonical);
        if (OrthoTree::is_loading_archive(ar))
          geom = ConvertCanonicalToMinSize<TFloatGA>(canonical);
      }
    }

    template<typename TFloatGA, typename TArchive, typename TContainer>
    void serializeAdapterGeometryVector(TArchive& ar, char const* name, TContainer& vec)
    {
      if constexpr (std::is_same_v<TContainer, std::monostate> || IsCanonicalVectorV<TFloatGA>)
      {
        ar& OrthoTree::make_nvp(name, vec);
      }
      else if constexpr (std::is_same_v<typename TContainer::value_type, typename TFloatGA::Vector>)
      {
        using Canonical = std::array<typename TFloatGA::FloatScalar, TFloatGA::DIMENSION_NO>;
        std::vector<Canonical> canonical;
        if (!OrthoTree::is_loading_archive(ar))
        {
          canonical.reserve(vec.size());
          for (auto const& item : vec)
            canonical.push_back(ConvertVectorToCanonical<TFloatGA>(item));
        }
        ar& OrthoTree::make_nvp(name, canonical);
        if (OrthoTree::is_loading_archive(ar))
        {
          vec.resize(canonical.size(), TFloatGA::MakePoint());
          for (std::size_t i = 0; i < canonical.size(); ++i)
            vec[i] = ConvertCanonicalToVector<TFloatGA>(canonical[i]);
        }
      }
      else
      {
        using TGeom = typename TContainer::value_type;
        using Canonical = decltype(ConvertMinSizeToCanonical<TFloatGA>(std::declval<TGeom const&>()));
        std::vector<Canonical> canonical;
        if (!OrthoTree::is_loading_archive(ar))
        {
          canonical.reserve(vec.size());
          for (auto const& item : vec)
            canonical.push_back(ConvertMinSizeToCanonical<TFloatGA>(item));
        }
        ar& OrthoTree::make_nvp(name, canonical);
        if (OrthoTree::is_loading_archive(ar))
        {
          vec.clear();
          vec.reserve(canonical.size());
          for (auto const& item : canonical)
            vec.push_back(ConvertCanonicalToMinSize<TFloatGA>(item));
        }
      }
    }

    template<typename TArchive, typename TGeometryAdapter>
    void serialize(TArchive& ar, GridSpaceIndexing<TGeometryAdapter>& grid)
    {
      using FloatGA = FloatGeometryAdapterOf<TGeometryAdapter>;

      ar& ORTHOTREE_NVP_M(grid, m_maxRasterResolution);
      ar& ORTHOTREE_NVP_M(grid, m_maxRasterID);
      serializeAdapterBox<FloatGA>(ar, "m_boxSpace", grid.m_boxSpace);
      serializeAdapterGeometry<FloatGA>(ar, "m_sizeInDimensions", grid.m_sizeInDimensions);
      ar& ORTHOTREE_NVP_M(grid, m_volumeOfOverallSpace);
      ar& ORTHOTREE_NVP_M(grid, m_rasterization);
    }

    template<typename TArchive, typename GA>
    void serialize(TArchive& ar, typename GridSpaceIndexing<GA>::NativeRasterizationFactors& factors)
    {
      ar& ORTHOTREE_NVP_M(factors, sizeInDimensions);
      ar& ORTHOTREE_NVP_M(factors, rasterizerFactors);
      ar& ORTHOTREE_NVP_M(factors, derasterizerFactors);
    }

    template<typename TArchive, typename GA>
    void serialize(TArchive& ar, typename GridSpaceIndexing<GA>::ForcedDoubleRasterizationFactors& factors)
    {
      ar& ORTHOTREE_NVP_M(factors, sizeInDimensions);
      ar& ORTHOTREE_NVP_M(factors, rasterizerFactors);
      ar& ORTHOTREE_NVP_M(factors, derasterizerFactors);
    }

    template<typename TArchive, std::size_t C, typename NID, typename CID, typename EID, typename NG, typename TFloatGA>
    void serialize(TArchive& ar, OrthoTreeNodeData<C, NID, CID, EID, NG, TFloatGA>& node)
    {
      using Node = OrthoTreeNodeData<C, NID, CID, EID, NG, TFloatGA>;

      auto serializedVersionID = Node::SERIALIZED_VERSION_ID;
      ar& ORTHOTREE_NVP(serializedVersionID);
      if (OrthoTree::is_loading_archive(ar) && serializedVersionID > Node::SERIALIZED_VERSION_ID)
        throw std::runtime_error("Unsupported OrthoTreeNodeData serialized version");

      ar& ORTHOTREE_NVP_M(node, m_children);
      ar& ORTHOTREE_NVP_M(node, m_childIndex);
      if constexpr (!std::is_same_v<NG, std::monostate>)
      {
        if constexpr (std::is_void_v<TFloatGA>)
          ar& ORTHOTREE_NVP_M(node, m_geometry);
        else
          serializeAdapterGeometry<TFloatGA>(ar, "m_geometry", node.m_geometry);
      }
    }


    template<typename T>
    class StdSpanSerializerProxy
    {
    public:
      StdSpanSerializerProxy(const std::span<T>& span, std::function<std::span<T>(std::size_t)>&& construct)
      : m_span(span)
      , m_construct(std::move(construct))
      {}

      template<typename TArchive>
      void serialize(TArchive& ar)
      {
        serialized_size_t size = static_cast<serialized_size_t>(m_span.size());
        ar& make_size_tag(size);

        if (OrthoTree::is_loading_archive(ar))
          m_span = m_construct(size);

        for (auto& item : m_span)
          ar & item;
      }

    private:
      std::span<T> m_span;
      std::function<std::span<T>(std::size_t)> m_construct;
    };

    template<typename NodeID, typename T>
    class NodeSegmentSerializerProxy
    {
    public:
      constexpr NodeSegmentSerializerProxy(NodeID& nodeID, typename MemoryResource<T>::MemorySegment& segment, MemoryResource<T>& memoryResource) noexcept
      : m_nodeID(nodeID)
      , m_segment(segment)
      , m_memoryResource(memoryResource)
      {}

      template<typename TArchive>
      void serialize(TArchive& ar)
      {
        ar& ORTHOTREE_NVP(m_nodeID);
        auto m_entityStorage = StdSpanSerializerProxy<T>(m_segment.segment, [&](std::size_t size) {
          if (size == 0)
            throw std::runtime_error("Invalid empty node segment during deserialization");
          m_segment = m_memoryResource.Allocate(size);
          return m_segment.segment;
        });
        ar& ORTHOTREE_NVP(m_entityStorage);
      }

    private:
      NodeID& m_nodeID;
      MemoryResource<T>::MemorySegment& m_segment;
      MemoryResource<T>& m_memoryResource;
    };

    template<typename TArchive, typename T, typename TNodes>
    void serializeMemoryResource(TArchive& ar, MemoryResource<T>& memoryResource, TNodes& nodes)
    {
      using NodeID = typename std::decay_t<TNodes>::key_type;
      using NodeSegment = NodeSegmentSerializerProxy<NodeID, T>;

      serialized_size_t nodeCount = 0;
      if (OrthoTree::is_loading_archive(ar))
      {
        ar& make_size_tag(nodeCount);
        if (nodeCount > nodes.size())
          throw std::runtime_error("MemoryResource nodeCount exceeds node map size");
        for (std::size_t i = 0; i < nodeCount; ++i)
        {
          NodeID nodeID = {};
          typename MemoryResource<T>::MemorySegment segment = {};
          auto m_segment = NodeSegment(nodeID, segment, memoryResource);

          ar & m_segment;

          auto it = nodes.find(nodeID);
          if (it == nodes.end())
            throw std::runtime_error("Invalid nodeID in serialized memory resource");
          if (!it->second.GetEntitySegment().segment.empty())
            throw std::runtime_error("Duplicate nodeID in serialized memory resource");
          it->second.GetEntitySegment() = std::move(segment);
        }
      }
      else
      {
        for (auto& [nodeID, node] : nodes)
          nodeCount += !node.IsEntitiesEmpty();

        ar& make_size_tag(nodeCount);

        for (auto& [nodeID, node] : nodes)
        {
          if (node.IsEntitiesEmpty())
            continue;

          auto nonConstNodeID = const_cast<NodeID&>(nodeID);
          auto m_segment = NodeSegment(nonConstNodeID, node.GetEntitySegment(), memoryResource);
          ar & m_segment;
        }
      }
    }


    template<typename TData, typename TNodeMap>
    class MemoryResourceContentSerializerProxy
    {
    public:
      MemoryResourceContentSerializerProxy(MemoryResource<TData>& memoryResource, TNodeMap& nodes)
      : m_memoryResource(memoryResource)
      , m_nodes(nodes)
      {}

      template<typename TArchive>
      void serialize(TArchive& ar)
      {
        serializeMemoryResource(ar, m_memoryResource, m_nodes);
      }

    private:
      MemoryResource<TData>& m_memoryResource;
      TNodeMap& m_nodes;
    };

    template<typename TData, typename TNodeMap>
    class MemoryResourceSerializerProxy
    {
    public:
      MemoryResourceSerializerProxy(MemoryResource<TData>& memoryResource, TNodeMap& nodes)
      : m_memoryResource(memoryResource)
      , m_nodes(nodes)
      {}

      template<typename TArchive>
      void serialize(TArchive& ar)
      {
        auto serializedVersionID = MemoryResource<TData>::SERIALIZED_VERSION_ID;
        ar& ORTHOTREE_NVP(serializedVersionID);
        if (OrthoTree::is_loading_archive(ar) && serializedVersionID > MemoryResource<TData>::SERIALIZED_VERSION_ID)
          throw std::runtime_error("Unsupported MemoryResource serialized version");

        serialized_size_t m_memorySize = 0;
        if (!OrthoTree::is_loading_archive(ar))
        {
          for (auto& [nodeID, node] : m_nodes)
            m_memorySize += static_cast<serialized_size_t>(node.GetEntitySegment().segment.size());

          ar& ORTHOTREE_NVP(m_memorySize);
        }
        else
        {
          // Version handling
          if (serializedVersionID < 1)
          {
            std::size_t m_memorySize_old = static_cast<std::size_t>(m_memorySize);
            ar& ORTHOTREE_NVP(m_memorySize_old);
            m_memorySize = static_cast<serialized_size_t>(m_memorySize_old);
          }
          else
          {
            ar& ORTHOTREE_NVP(m_memorySize);
          }

          constexpr std::size_t kMinPreallocCap = 65536;
          std::size_t const maxReasonableInit = m_nodes.size() > ((std::numeric_limits<std::size_t>::max)() / 64)
                                                ? (std::numeric_limits<std::size_t>::max)()
                                                : (std::max)(kMinPreallocCap, m_nodes.size() * 64);
          m_memoryResource.Reset();
          m_memoryResource.Init((std::min<std::size_t>)(m_memorySize, maxReasonableInit));
        }

        auto m_content = MemoryResourceContentSerializerProxy(m_memoryResource, m_nodes);
        ar& ORTHOTREE_NVP(m_content);
      }

    private:
      MemoryResource<TData>& m_memoryResource;
      TNodeMap& m_nodes;
    };

  } // namespace detail


  template<typename TArchive, std::size_t N>
  auto serialize(TArchive& ar, std::bitset<N>& val) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {
    std::string bits;
    if (!OrthoTree::is_loading_archive(ar))
      bits = val.to_string();
    ar& OrthoTree::make_nvp("bits", bits);
    if (OrthoTree::is_loading_archive(ar))
    {
      if (bits.size() != N)
        throw std::runtime_error("std::bitset size mismatch during deserialization");
      val = std::bitset<N>(bits);
    }
  }


  // --- Core Serialization ---

  // OrthoTreeCoreBase
  template<typename TArchive, typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  void serialize(TArchive& ar, OrthoTreeCoreBase<TEntityAdapter, TGeometryAdapter, TConfiguration>& core)
  {
    using TCore = OrthoTreeCoreBase<TEntityAdapter, TGeometryAdapter, TConfiguration>;
    using FloatGA = FloatGeometryAdapterOf<TGeometryAdapter>;
    auto serializedVersionID = TCore::SERIALIZED_VERSION_ID;
    ar& ORTHOTREE_NVP(serializedVersionID);
    if (OrthoTree::is_loading_archive(ar) && serializedVersionID > TCore::SERIALIZED_VERSION_ID)
      throw std::runtime_error("Unsupported OrthoTreeCoreBase serialized version");
    std::uint64_t m_maxElementNum = static_cast<std::uint64_t>(core.m_maxElementNum);
    ar& ORTHOTREE_NVP(m_maxElementNum);
    if (OrthoTree::is_loading_archive(ar))
      core.m_maxElementNum = static_cast<std::size_t>(m_maxElementNum);
    ar& ORTHOTREE_NVP_M(core, m_maxDepthID);
    detail::serializeAdapterGeometry<FloatGA>(ar, "m_nominalTreeBox", core.m_nominalTreeBox);
    detail::serializeAdapterGeometry<FloatGA>(ar, "m_realTreeBox", core.m_realTreeBox);
    detail::serializeAdapterGeometryVector<FloatGA>(ar, "m_nodeSize", core.m_nodeSize);
  }

  // StaticLinearOrthoTreeCore
  template<typename TArchive, typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  void serialize(TArchive& ar, StaticLinearOrthoTreeCore<TEntityAdapter, TGeometryAdapter, TConfiguration>& core)
  {
    using TCore = StaticLinearOrthoTreeCore<TEntityAdapter, TGeometryAdapter, TConfiguration>;
    using FloatGA = FloatGeometryAdapterOf<TGeometryAdapter>;
    auto serializedVersionID = TCore::SERIALIZED_VERSION_ID;
    ar& ORTHOTREE_NVP(serializedVersionID);
    if (OrthoTree::is_loading_archive(ar) && serializedVersionID > TCore::SERIALIZED_VERSION_ID)
      throw std::runtime_error("Unsupported StaticLinearOrthoTreeCore serialized version");

    ar& make_nvp("base", static_cast<OrthoTreeCoreBase<TEntityAdapter, TGeometryAdapter, TConfiguration>&>(core));
    ar& ORTHOTREE_NVP_M(core, m_nodes);
    ar& ORTHOTREE_NVP_M(core, m_nodeDepthIDs);
    ar& ORTHOTREE_NVP_M(core, m_entityStorage);
    detail::serializeAdapterGeometryVector<FloatGA>(ar, "m_nodeGeometry", core.m_nodeGeometry);
    if (OrthoTree::is_loading_archive(ar))
    {
      std::visit(
        [&](auto const& storage) {
          auto const nodeCount = storage.nodeEntitySegment.size();
          if (core.m_nodeDepthIDs.size() != nodeCount || storage.nodeChildSegmentBegins.size() > (nodeCount == 0 ? std::size_t{ 1 } : nodeCount + 1))
            throw std::runtime_error("StaticLinearOrthoTreeCore: node/depth size mismatch");

          if constexpr (TConfiguration::NODE_GEOMETRY_STORAGE != NodeGeometryStorage::None)
          {
            if (core.m_nodeGeometry.size() != nodeCount)
              throw std::runtime_error("StaticLinearOrthoTreeCore: node/geometry size mismatch");
          }

          if (nodeCount > 0)
          {
            std::size_t prevBegin = 0;
            for (auto const begin : storage.nodeChildSegmentBegins)
            {
              if (begin > nodeCount || begin < prevBegin)
                throw std::runtime_error("StaticLinearOrthoTreeCore: nodeChildSegmentBegins out of range");
              prevBegin = begin;
            }
          }

          auto const maxDepthID = core.GetMaxDepthID();
          if (maxDepthID != INVALID_DEPTH)
          {
            for (auto const depthID : core.m_nodeDepthIDs)
            {
              if (depthID > maxDepthID)
                throw std::runtime_error("StaticLinearOrthoTreeCore: node depth out of range");
            }
          }

          auto const entityCount = core.m_entityStorage.size();
          for (auto const& seg : storage.nodeEntitySegment)
          {
            if (seg.begin > entityCount || seg.length > entityCount - seg.begin)
              throw std::runtime_error("StaticLinearOrthoTreeCore: node entity segment out of range");
          }
        },
        core.m_nodes);
    }
  }


  // DynamicHashOrthoTreeCore
  template<typename TArchive, typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  void serialize(TArchive& ar, DynamicHashOrthoTreeCore<TEntityAdapter, TGeometryAdapter, TConfiguration>& core)
  {
    using TCore = DynamicHashOrthoTreeCore<TEntityAdapter, TGeometryAdapter, TConfiguration>;

    ar& make_nvp("base", static_cast<TCore::Base&>(core));

    auto serializedVersionID = TCore::SERIALIZED_VERSION_ID;
    ar& ORTHOTREE_NVP(serializedVersionID);
    if (OrthoTree::is_loading_archive(ar) && serializedVersionID > TCore::SERIALIZED_VERSION_ID)
      throw std::runtime_error("Unsupported DynamicHashOrthoTreeCore serialized version");

    ar& ORTHOTREE_NVP_M(core, m_nodes);
    ar& ORTHOTREE_NVP_M(core, m_reverseMap);
    ar& ORTHOTREE_NVP_M(core, m_spaceIndexing);

    auto m_memoryResource = detail::MemoryResourceSerializerProxy(core.m_memoryResource, core.m_nodes);
    ar& ORTHOTREE_NVP(m_memoryResource);
  }


  // StaticBVHLinearCore
  template<typename TArchive, typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  void serialize(TArchive& ar, StaticBVHLinearCore<TEntityAdapter, TGeometryAdapter, TConfiguration>& core)
  {
    using TCore = StaticBVHLinearCore<TEntityAdapter, TGeometryAdapter, TConfiguration>;
    using FloatGA = FloatGeometryAdapterOf<TGeometryAdapter>;

    auto serializedVersionID = TCore::SERIALIZED_VERSION_ID;
    ar& ORTHOTREE_NVP(serializedVersionID);
    if (OrthoTree::is_loading_archive(ar) && serializedVersionID > TCore::SERIALIZED_VERSION_ID)
      throw std::runtime_error("Unsupported StaticBVHLinearCore serialized version");

    ar& ORTHOTREE_NVP_M(core, m_maxDepthNo);
    std::uint64_t m_maxElementNum = static_cast<std::uint64_t>(core.m_maxElementNum);
    ar& ORTHOTREE_NVP(m_maxElementNum);
    if (OrthoTree::is_loading_archive(ar))
      core.m_maxElementNum = static_cast<std::size_t>(m_maxElementNum);
    ar& ORTHOTREE_NVP_M(core, m_entityStorage);
    detail::serializeAdapterGeometryVector<FloatGA>(ar, "m_nodeGeometry", core.m_nodeGeometry);
    ar& ORTHOTREE_NVP_M(core, m_nodes);
    if (OrthoTree::is_loading_archive(ar))
    {
      std::visit(
        [&](auto const& storage) {
          auto const nodeCount = storage.nodeEntitySegment.size();
          if (core.m_nodeGeometry.size() != nodeCount || storage.nodeChildSegmentBegins.size() > (nodeCount == 0 ? std::size_t{ 1 } : nodeCount + 1))
            throw std::runtime_error("StaticBVHLinearCore: node/geometry size mismatch");
          if (nodeCount > 0)
          {
            std::size_t prevBegin = 0;
            for (auto const begin : storage.nodeChildSegmentBegins)
            {
              if (begin > nodeCount || begin < prevBegin)
                throw std::runtime_error("StaticBVHLinearCore: nodeChildSegmentBegins out of range");
              prevBegin = begin;
            }
          }
          auto const entityCount = core.m_entityStorage.size();
          for (auto const& seg : storage.nodeEntitySegment)
          {
            if (seg.begin > entityCount || seg.length > entityCount - seg.begin)
              throw std::runtime_error("StaticBVHLinearCore: node entity segment out of range");
          }
        },
        core.m_nodes);
    }
  }


  // OrthoTreeQueryBase
  template<typename TArchive, typename TCore>
  void serialize(TArchive& ar, OrthoTreeQueryBase<TCore>& query)
  {
    ar& make_nvp("base", static_cast<TCore&>(query));
  }

  // OrthoTreeManaged
  template<typename TArchive, typename TCore>
  void serialize(TArchive& ar, OrthoTreeManaged<TCore>& managed)
  {
    ar& ORTHOTREE_NVP_M(managed, m_tree);
    ar& ORTHOTREE_NVP_M(managed, m_entities);
  }


  // EmbeddedResourcePmrMap
  template<typename TArchive, typename PmrMap>
  void serialize(TArchive& ar, detail::EmbeddedResourcePmrMap<PmrMap>& pmrMap)
  {
    auto& m_data = pmrMap.Underlying();
    ar& ORTHOTREE_NVP(m_data);
  }


#if defined(ORTHOTREE_SERIALIZATION_BOOST_ARCHIVE_AVAILABLE)
  // --- Boost Compatibility Bridge ---
  // Boost.Serialization looks here via ADL for a 3-parameter version.
  // We provide it here but hide it from Cereal archives using SFINAE,
  // because Cereal's versioning system can cause unwanted wrappers in JSON/XML.
  template<typename TArchive, typename T>
  inline auto serialize(TArchive& ar, T& t, const unsigned int /*version*/) -> std::enable_if_t<!detail::is_cereal_archive_v<TArchive>, void>
  {
    serialize(ar, t);
  }
#endif
} // namespace OrthoTree
#endif // ORTHOTREE_SERIALIZATION_H


namespace OrthoTree
{
  template<typename TArchive, typename T1, typename T2>
  auto serialize(TArchive& ar, std::pair<T1, T2>& val) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {
    ar& make_nvp("key", const_cast<std::remove_const_t<T1>&>(val.first));
    ar& make_nvp("value", val.second);
  }

  template<typename TArchive>
  auto serialize(TArchive&, std::monostate&) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {}

  template<typename TArchive>
  auto serialize(TArchive&, std::nullptr_t&) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {}
} // namespace OrthoTree


namespace OrthoTree
{
  // std::array
  template<typename TArchive, typename T, std::size_t N>
  auto serialize(TArchive& ar, std::array<T, N>& val) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {
    serialized_size_t size = static_cast<serialized_size_t>(N);
    ar& make_size_tag(size);
    if (OrthoTree::is_loading_archive(ar) && size != static_cast<serialized_size_t>(N))
      throw std::runtime_error("std::array size mismatch during deserialization");
    for (auto& item : val)
      ar & item;
  }

} // namespace OrthoTree


namespace OrthoTree
{
  // std::map
  template<typename TArchive, typename K, typename V, typename Compare, typename Alloc>
  auto serialize(TArchive& ar, std::map<K, V, Compare, Alloc>& val) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {
    serialized_size_t size = static_cast<serialized_size_t>(val.size());
    ar& make_size_tag(size);

    if (ar.is_loading())
    {
      val.clear();
      for (std::size_t i = 0; i < size; ++i)
      {
        std::pair<K, V> item;
        ar & item;
        val.emplace(std::move(item.first), std::move(item.second));
      }
    }
    else
    {
      for (auto& item : val)
      {
        ar& const_cast<std::pair<K const, V>&>(item);
      }
    }
  }

} // namespace OrthoTree


namespace OrthoTree
{
  // std::unordered_map
  template<typename TArchive, typename K, typename V, typename Hash, typename KeyEqual, typename Alloc>
  auto serialize(TArchive& ar, std::unordered_map<K, V, Hash, KeyEqual, Alloc>& val) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {
    serialized_size_t size = static_cast<serialized_size_t>(val.size());
    ar& make_size_tag(size);

    if (ar.is_loading())
    {
      val.clear();
      for (std::size_t i = 0; i < size; ++i)
      {
        std::pair<K, V> item;
        ar & item;
        val.emplace(std::move(item.first), std::move(item.second));
      }
    }
    else
    {
      for (auto& item : val)
      {
        ar& const_cast<std::pair<K const, V>&>(item);
      }
    }
  }

} // namespace OrthoTree


namespace OrthoTree
{
  // std::optional
  template<typename TArchive, typename T>
  auto serialize(TArchive& ar, std::optional<T>& val) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {
    bool has_value = val.has_value();
    ar& make_nvp("has_value", has_value);

    if (ar.is_loading())
    {
      if (has_value)
      {
        T item;
        ar& make_nvp("value", item);
        val = std::move(item);
      }
      else
        val = std::nullopt;
    }
    else
    {
      if (has_value)
        ar& make_nvp("value", *val);
    }
  }

} // namespace OrthoTree


namespace OrthoTree
{
  // std::unique_ptr
  template<typename TArchive, typename T, typename D>
  auto serialize(TArchive& ar, std::unique_ptr<T, D>& val)
    -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive> && !std::is_unbounded_array_v<T>>
  {
    bool has_value = (val != nullptr);
    ar& make_nvp("has_value", has_value);

    if (ar.is_loading())
    {
      if (has_value)
      {
        T item{};
        ar& make_nvp("value", item);
        val.reset(new T(std::move(item)));
      }
      else
        val.reset();
    }
    else
    {
      if (has_value)
        ar& make_nvp("value", *val);
    }
  }

  // std::shared_ptr
  template<typename TArchive, typename T>
  auto serialize(TArchive& ar, std::shared_ptr<T>& val) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive> && !std::is_unbounded_array_v<T>>
  {
    bool has_value = (val != nullptr);
    ar& make_nvp("has_value", has_value);

    if (ar.is_loading())
    {
      if (has_value)
      {
        T item{};
        ar& make_nvp("value", item);
        val = std::make_shared<T>(std::move(item));
      }
      else
        val.reset();
    }
    else
    {
      if (has_value)
        ar& make_nvp("value", *val);
    }
  }

} // namespace OrthoTree


namespace OrthoTree
{
  // std::set
  template<typename TArchive, typename K, typename Compare, typename Alloc>
  auto serialize(TArchive& ar, std::set<K, Compare, Alloc>& val) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {
    serialized_size_t size = static_cast<serialized_size_t>(val.size());
    ar& make_size_tag(size);

    if (ar.is_loading())
    {
      val.clear();
      for (std::size_t i = 0; i < size; ++i)
      {
        K key;
        ar & key;
        val.emplace(std::move(key));
      }
    }
    else
    {
      for (auto& item : val)
        ar& const_cast<K&>(item);
    }
  }

} // namespace OrthoTree


namespace OrthoTree
{
  // std::variant
  template<typename TArchive, typename... Types>
  auto serialize(TArchive& ar, std::variant<Types...>& val) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {
    if (!ar.is_loading() && val.valueless_by_exception())
      throw std::runtime_error("Cannot serialize valueless std::variant");

    serialized_size_t index = static_cast<serialized_size_t>(val.index());
    ar& make_nvp("index", index);

    if (ar.is_loading())
    {
      if (index >= sizeof...(Types))
        throw std::runtime_error("std::variant index out of range during deserialization");

      auto load_variant_index = [&]<std::size_t I>(std::integral_constant<std::size_t, I>) {
        if (I == index)
        {
          using T = std::variant_alternative_t<I, std::variant<Types...>>;
          T item{};
          ar& make_nvp("value", item);
          val = std::move(item);
          return true;
        }
        return false;
      };

      auto visitor = [&]<std::size_t... Is>(std::index_sequence<Is...>) {
        (load_variant_index(std::integral_constant<std::size_t, Is>{}) || ...);
      };

      visitor(std::index_sequence_for<Types...>{});
    }
    else
    {
      std::visit([&ar](auto& item) { ar& make_nvp("value", item); }, val);
    }
  }

} // namespace OrthoTree


#ifdef __cpp_lib_constexpr_inplace_vector
#include <inplace_vector>
#endif

namespace OrthoTree
{
  // std::vector
  template<typename TArchive, typename T, typename Alloc>
  auto serialize(TArchive& ar, std::vector<T, Alloc>& val) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {
    serialized_size_t size = static_cast<serialized_size_t>(val.size());
    ar& make_size_tag(size);
    if (ar.is_loading())
    {
      val.clear();
      val.reserve((std::min<std::size_t>)(size, 1024));
      for (serialized_size_t i = 0; i < size; ++i)
      {
        T item{};
        ar & item;
        val.push_back(std::move(item));
      }
    }
    else
    {
      if constexpr (std::is_same_v<T, bool>)
      {
        for (bool item : val)
          ar & item;
      }
      else
      {
        for (auto& item : val)
          ar & item;
      }
    }
  }

#ifdef __cpp_lib_constexpr_inplace_vector
  // std::inplace_vector (C++26)
  template<typename TArchive, typename T, std::size_t N>
  auto serialize(TArchive& ar, std::inplace_vector<T, N>& val) -> std::enable_if_t<is_stl_serialization_enabled_v<TArchive>>
  {
    serialized_size_t size = static_cast<serialized_size_t>(val.size());
    ar& make_size_tag(size);
    if (ar.is_loading())
    {
      if (size > N)
        throw std::runtime_error("std::inplace_vector capacity exceeded during deserialization");
      val.clear();
      for (std::size_t i = 0; i < size; ++i)
      {
        val.push_back(load_construct<TArchive, T>::load(ar));
      }
    }
    else
    {
      for (auto& item : val)
        ar & item;
    }
  }
#endif

} // namespace OrthoTree


#ifndef ORTHOTREE_SERIALIZATION_BINARY_ARCHIVE_H
#define ORTHOTREE_SERIALIZATION_BINARY_ARCHIVE_H


namespace OrthoTree
{
  // Endianness handling
  enum class Endianness
  {
    Little = 0,
    Big = 1
  };

  inline constexpr Endianness native_endian = (std::endian::native == std::endian::little) ? Endianness::Little : Endianness::Big;

  // Swap bytes for endian conversion
  template<typename T>
  T swap_endian(T val)
  {
    static_assert(std::is_arithmetic_v<T>, "swap_endian only works for arithmetic types");
    T res;
    auto* src = reinterpret_cast<const unsigned char*>(&val);
    auto* dst = reinterpret_cast<unsigned char*>(&res);
    for (std::size_t i = 0; i < sizeof(T); ++i)
    {
      dst[i] = src[sizeof(T) - 1 - i];
    }
    return res;
  }

  class BinaryArchive
  {
  protected:
    std::istream* m_istream = nullptr;
    std::ostream* m_ostream = nullptr;
    bool m_is_loading;
    Endianness m_target_endian;

    void read_bytes(char* dst, std::size_t count)
    {
      if (!m_istream || !m_istream->read(dst, static_cast<std::streamsize>(count)))
        throw std::runtime_error("BinaryArchive: stream read failed");
    }

    void write_bytes(char const* src, std::size_t count)
    {
      if (!m_ostream || !m_ostream->write(src, static_cast<std::streamsize>(count)))
        throw std::runtime_error("BinaryArchive: stream write failed");
    }

  public:
    BinaryArchive(std::iostream& stream, bool is_loading, Endianness target_endian = Endianness::Little)
    : m_istream(&stream)
    , m_ostream(&stream)
    , m_is_loading(is_loading)
    , m_target_endian(target_endian)
    {}

    BinaryArchive(std::istream& stream, Endianness target_endian = Endianness::Little)
    : m_istream(&stream)
    , m_is_loading(true)
    , m_target_endian(target_endian)
    {}

    BinaryArchive(std::ostream& stream, Endianness target_endian = Endianness::Little)
    : m_ostream(&stream)
    , m_is_loading(false)
    , m_target_endian(target_endian)
    {}

    constexpr bool is_loading() const { return m_is_loading; }
    constexpr bool is_saving() const { return !m_is_loading; }

    template<typename T>
    BinaryArchive& operator&(T& val)
    {
      if constexpr (std::is_same_v<T, bool>)
      {
        if (m_is_loading)
        {
          uint8_t raw = 0;
          read_bytes(reinterpret_cast<char*>(&raw), sizeof(raw));
          val = (raw != 0);
        }
        else
        {
          uint8_t raw = val ? 1 : 0;
          write_bytes(reinterpret_cast<char const*>(&raw), sizeof(raw));
        }
      }
      else if constexpr (std::is_arithmetic_v<T>)
      {
        if (m_is_loading)
        {
          T tmp{};
          read_bytes(reinterpret_cast<char*>(&tmp), sizeof(T));
          if (m_target_endian != native_endian)
            tmp = swap_endian(tmp);
          val = tmp;
        }
        else
        {
          T out = val;
          if (m_target_endian != native_endian)
            out = swap_endian(val);
          write_bytes(reinterpret_cast<const char*>(&out), sizeof(T));
        }
      }
      else if constexpr (std::is_same_v<T, std::string>)
      {
        if (m_is_loading)
        {
          serialized_size_t size = 0;
          (*this)(size);
          val.clear();
          constexpr std::size_t chunkCap = 65536;
          if (size <= chunkCap)
          {
            val.resize(size);
            if (size > 0)
              read_bytes(val.data(), size);
          }
          else
          {
            std::size_t remaining = size;
            std::string chunk(chunkCap, '\0');
            while (remaining > 0)
            {
              std::size_t const step = remaining < chunkCap ? remaining : chunkCap;
              read_bytes(chunk.data(), step);
              val.append(chunk.data(), step);
              remaining -= step;
            }
          }
        }
        else
        {
          serialized_size_t size = static_cast<serialized_size_t>(val.size());
          (*this)(size);
          if (size > 0)
            write_bytes(val.data(), size);
        }
      }
      else if constexpr (requires { val.serialize(*this); })
      {
        val.serialize(*this);
      }
      else
      {
        serialize(*this, val);
      }
      return *this;
    }

    template<typename T>
    BinaryArchive& operator&(const T& val)
    {
      if (m_is_loading)
      {
        // This should never happen if used correctly via make_nvp for const objects
        // but we need it for compilation of saving paths.
        throw std::runtime_error("Cannot load into const object");
      }

      if constexpr (std::is_same_v<T, bool>)
      {
        uint8_t raw = val ? 1 : 0;
        write_bytes(reinterpret_cast<char const*>(&raw), sizeof(raw));
      }
      else if constexpr (std::is_arithmetic_v<T>)
      {
        T out = val;
        if (m_target_endian != native_endian)
          out = swap_endian(val);
        write_bytes(reinterpret_cast<const char*>(&out), sizeof(T));
      }
      else if constexpr (std::is_same_v<T, std::string>)
      {
        serialized_size_t size = static_cast<serialized_size_t>(val.size());
        (*this)(size);
        if (size > 0)
          write_bytes(val.data(), size);
      }
      else if constexpr (requires { val.serialize(*this); })
      {
        const_cast<T&>(val).serialize(*this);
      }
      else
      {
        serialize(*this, const_cast<T&>(val));
      }
      return *this;
    }

    // SizeTag: write/read the size value
    template<typename T>
    BinaryArchive& operator&(SizeTag<T> tag)
    {
      return (*this & tag.value);
    }

    // Support any type that is an NVP
    template<typename TNVP>
      requires(is_nvp_v<TNVP>)
    auto operator&(TNVP&& nvp) -> BinaryArchive&
    {
      return (*this & detail::get_nvp_value(nvp));
    }

    template<typename... Args>
    BinaryArchive& operator()(Args&&... args)
    {
      ((*this & std::forward<Args>(args)), ...);
      return *this;
    }
  };

  class BinaryOutputArchive : public BinaryArchive
  {
  public:
    BinaryOutputArchive(std::ostream& stream, Endianness target_endian = Endianness::Little)
    : BinaryArchive(stream, target_endian)
    {}
  };

  class BinaryInputArchive : public BinaryArchive
  {
  public:
    BinaryInputArchive(std::istream& stream, Endianness target_endian = Endianness::Little)
    : BinaryArchive(stream, target_endian)
    {}
  };

  // Specialization for traits
  template<>
  struct is_orthotree_archive<BinaryArchive> : std::true_type
  {};
  template<>
  struct is_orthotree_archive<BinaryOutputArchive> : std::true_type
  {};
  template<>
  struct is_orthotree_archive<BinaryInputArchive> : std::true_type
  {};

  template<>
  struct is_stl_serialization_enabled<BinaryArchive> : std::true_type
  {};
  template<>
  struct is_stl_serialization_enabled<BinaryOutputArchive> : std::true_type
  {};
  template<>
  struct is_stl_serialization_enabled<BinaryInputArchive> : std::true_type
  {};

} // namespace OrthoTree
#endif // ORTHOTREE_SERIALIZATION_BINARY_ARCHIVE_H

// --- Start of Guarded Adapter: MSGPACK ---
#if defined(ORTHOTREE_SERIALIZATION_MSGPACK_SUPPORT) || defined(MSGPACK_HPP)


#ifndef ORTHOTREE_SERIALIZATION_MSGPACK_ARCHIVE_H
#define ORTHOTREE_SERIALIZATION_MSGPACK_ARCHIVE_H


#ifndef ORTHOTREE_SERIALIZATION_MSGPACK_INCLUDE
#define ORTHOTREE_SERIALIZATION_MSGPACK_INCLUDE <msgpack.hpp>
#endif

#include ORTHOTREE_SERIALIZATION_MSGPACK_INCLUDE


namespace OrthoTree
{
  class MsgPackArchive;

  // Specialization for traits
  template<>
  struct is_orthotree_archive<MsgPackArchive> : std::true_type
  {};

  template<>
  struct is_stl_serialization_enabled<MsgPackArchive> : std::true_type
  {};

  // A simple MsgPack Output Archive that works with our serialize functions
  class MsgPackArchive
  {
  protected:
    msgpack::sbuffer m_buffer;
    msgpack::packer<msgpack::sbuffer> m_packer;
    std::ostream& m_os;

  public:
    MsgPackArchive(std::ostream& os)
    : m_packer(m_buffer)
    , m_os(os)
    {}

    ~MsgPackArchive() { m_os.write(m_buffer.data(), m_buffer.size()); }

    constexpr bool is_loading() const { return false; }
    constexpr bool is_saving() const { return true; }

    // SizeTag: MsgPack uses array headers
    template<typename T>
    MsgPackArchive& operator&(SizeTag<T> tag)
    {
      m_packer.pack_array(static_cast<serialized_size_t>(tag.value));
      return *this;
    }

    // NameValuePair: We can pack as a map or just the value.
    // To stay consistent with JSON/XML, we'll use maps if it's a named object.
    template<typename TNVP>
      requires(requires(TNVP nvp) {
        detail::get_nvp_name(nvp);
        detail::get_nvp_value(nvp);
      })
    MsgPackArchive& operator&(TNVP&& nvp)
    {
      // For simplicity in this bridge, we pack the value directly.
      // If full Map support is needed, we'd need to track scope.
      serialize_value(detail::get_nvp_value(nvp));
      return *this;
    }

    template<typename T>
    auto operator&(T& val) -> std::enable_if_t<!is_size_tag_v<std::remove_cv_t<T>> && !is_nvp_v<std::remove_cv_t<T>>, MsgPackArchive&>
    {
      serialize_value(val);
      return *this;
    }

    template<typename T>
    auto operator&(T const& val) -> std::enable_if_t<!is_size_tag_v<std::remove_cv_t<T>> && !is_nvp_v<std::remove_cv_t<T>>, MsgPackArchive&>
    {
      serialize_value(val);
      return *this;
    }

    template<typename... Args>
    MsgPackArchive& operator()(Args&&... args)
    {
      ((*this & std::forward<Args>(args)), ...);
      return *this;
    }

  protected:
    template<typename T>
    void serialize_value(T const& val)
    {
      if constexpr (std::is_arithmetic_v<T>)
      {
        m_packer.pack(val);
      }
      else if constexpr (std::is_same_v<T, std::string>)
      {
        m_packer.pack(val);
      }
      else if constexpr (std::is_same_v<T, std::monostate>)
      {
        m_packer.pack_nil();
      }
      else if constexpr (std::is_same_v<T, std::nullptr_t>)
      {
        m_packer.pack_nil();
      }
      else if constexpr (requires { const_cast<T&>(val).serialize(*this); })
      {
        const_cast<T&>(val).serialize(*this);
      }
      else if constexpr (is_stl_serialization_enabled_v<MsgPackArchive>)
      {
        serialize(*this, const_cast<T&>(val));
      }
      else
      {
        static_assert(false, "Type not serializable");
      }
    }
  };
} // namespace OrthoTree
#endif // ORTHOTREE_SERIALIZATION_MSGPACK_ARCHIVE_H

#endif
// --- End of Guarded Adapter: MSGPACK ---


namespace BasicTypesXYZ // Replaceable with similarly build geometry types
{
  using float_t = float;

  struct Point2D
  {
    float_t x;
    float_t y;
  };

  struct Point3D
  {
    float_t x;
    float_t y;
    float_t z;
  };

  struct BoundingBox2D
  {
    Point2D Min;
    Point2D Max;
  };

  struct BoundingBox3D
  {
    Point3D Min;
    Point3D Max;
  };

  struct Ray2D
  {
    Point2D BasePoint;
    Point2D Heading;
  };

  struct Ray3D
  {
    Point3D BasePoint;
    Point3D Heading;
  };

  struct Plane2D
  {
    float_t OrigoDistance;
    Point2D Normal;
  };

  struct Plane3D
  {
    float_t OrigoDistance;
    Point3D Normal;
  };
} // namespace BasicTypesXYZ


namespace OrthoTree
{
  namespace XYAdaptor2D
  {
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

      static constexpr xy_geometry_type GetPointC(XYPoint2D const& pt, dim_t dimensionID)
      {
        switch (dimensionID)
        {
        case 0: return pt.x;
        case 1: return pt.y;
        default: assert(false); std::terminate();
        }
      }

      static constexpr void SetPointC(XYPoint2D& pt, dim_t dimensionID, xy_geometry_type value)
      {
        switch (dimensionID)
        {
        case 0: pt.x = value; break;
        case 1: pt.y = value; break;
        default: assert(false); std::terminate();
        }
      }


      static constexpr void SetBoxMinC(XYBoundingBox2D& box, dim_t dimensionID, xy_geometry_type value) { SetPointC(box.Min, dimensionID, value); }
      static constexpr void SetBoxMaxC(XYBoundingBox2D& box, dim_t dimensionID, xy_geometry_type value) { SetPointC(box.Max, dimensionID, value); }
      static constexpr xy_geometry_type GetBoxMinC(XYBoundingBox2D const& box, dim_t dimensionID) { return GetPointC(box.Min, dimensionID); }
      static constexpr xy_geometry_type GetBoxMaxC(XYBoundingBox2D const& box, dim_t dimensionID) { return GetPointC(box.Max, dimensionID); }

      static constexpr XYPoint2D const& GetRayDirection(XYRay2D const& ray) noexcept { return ray.Heading; }
      static constexpr XYPoint2D const& GetRayOrigin(XYRay2D const& ray) noexcept { return ray.BasePoint; }

      static constexpr XYPoint2D const& GetPlaneNormal(XYPlane2D const& plane) noexcept { return plane.Normal; }
      static constexpr xy_geometry_type GetPlaneOrigoDistance(XYPlane2D const& plane) noexcept { return plane.OrigoDistance; }
    };

    using XYGeometryAdapter = GeneralGeometryAdapter<XYBaseGeometryAdapter>;
  } // namespace XYAdaptor2D


  namespace XYZAdaptor3D
  {
    using xyz_geometry_type = BasicTypesXYZ::float_t;
    using XYZPoint3D = BasicTypesXYZ::Point3D;
    using XYZBoundingBox3D = BasicTypesXYZ::BoundingBox3D;
    using XYZRay3D = BasicTypesXYZ::Ray3D;
    using XYZPlane3D = BasicTypesXYZ::Plane3D;

    struct XYZAdaptorBasics
    {
      using Scalar = xyz_geometry_type;
      using FloatScalar = xyz_geometry_type;
      using Vector = XYZPoint3D;
      using Box = XYZBoundingBox3D;
      using Ray = XYZRay3D;
      using Plane = XYZPlane3D;

      static constexpr dim_t DIMENSION_NO = 3;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

      static constexpr XYZPoint3D MakePoint() noexcept { return {}; };
      static constexpr XYZBoundingBox3D MakeBox() noexcept { return {}; };

      static constexpr xyz_geometry_type GetPointC(XYZPoint3D const& pt, dim_t dimensionID) noexcept
      {
        switch (dimensionID)
        {
        case 0: return pt.x;
        case 1: return pt.y;
        case 2: return pt.z;
        default: assert(false); std::terminate();
        }
      }

      static constexpr void SetPointC(XYZPoint3D& pt, dim_t dimensionID, xyz_geometry_type value) noexcept
      {
        switch (dimensionID)
        {
        case 0: pt.x = value; break;
        case 1: pt.y = value; break;
        case 2: pt.z = value; break;
        default: assert(false); std::terminate();
        }
      }

      static constexpr void SetBoxMinC(XYZBoundingBox3D& box, dim_t dimensionID, xyz_geometry_type value) { SetPointC(box.Min, dimensionID, value); }
      static constexpr void SetBoxMaxC(XYZBoundingBox3D& box, dim_t dimensionID, xyz_geometry_type value) { SetPointC(box.Max, dimensionID, value); }
      static constexpr xyz_geometry_type GetBoxMinC(XYZBoundingBox3D const& box, dim_t dimensionID) { return GetPointC(box.Min, dimensionID); }
      static constexpr xyz_geometry_type GetBoxMaxC(XYZBoundingBox3D const& box, dim_t dimensionID) { return GetPointC(box.Max, dimensionID); }

      static constexpr XYZPoint3D const& GetRayDirection(XYZRay3D const& ray) noexcept { return ray.Heading; }
      static constexpr XYZPoint3D const& GetRayOrigin(XYZRay3D const& ray) noexcept { return ray.BasePoint; }

      static constexpr XYZPoint3D const& GetPlaneNormal(XYZPlane3D const& plane) noexcept { return plane.Normal; }
      static constexpr xyz_geometry_type GetPlaneOrigoDistance(XYZPlane3D const& plane) noexcept { return plane.OrigoDistance; }
    };

    using XYZGeometryAdapter = GeneralGeometryAdapter<XYZAdaptorBasics>;


  } // namespace XYZAdaptor3D
} // namespace OrthoTree

namespace XYZ
{
  using namespace OrthoTree;
  using namespace OrthoTree::XYAdaptor2D;
  using namespace OrthoTree::XYZAdaptor3D;

  using QuadtreePoint = OrthoTreeBase<PointEntitySpanAdapter<XYPoint2D>, XYGeometryAdapter, PointConfiguration<>>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBox = OrthoTreeBase<BoxEntitySpanAdapter<XYBoundingBox2D>, XYGeometryAdapter, BoxConfiguration<IS_LOOSE_TREE>>;

  using QuadtreePointM = OrthoTreeManaged<QuadtreePoint>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxCs = OrthoTreeManaged<QuadtreeBox<IS_LOOSE_TREE>>;
  using QuadtreeBoxM = QuadtreeBoxCs<true>;

  using OctreePoint = OrthoTreeBase<PointEntitySpanAdapter<XYZPoint3D>, XYZGeometryAdapter, PointConfiguration<>>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBox = OrthoTreeBase<BoxEntitySpanAdapter<XYZBoundingBox3D>, XYZGeometryAdapter, BoxConfiguration<IS_LOOSE_TREE>>;


  using OcreePointC = OrthoTreeManaged<OctreePoint>;
  using OctreePointM = OcreePointC;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxCs = OrthoTreeManaged<OctreeBox<IS_LOOSE_TREE>>;
  using OctreeBoxM = OctreeBoxCs<true>;


  // Map types
  template<typename Entity>
  using Map = std::unordered_map<int, Entity>;

  using QuadtreePointMap = OrthoTreeBase<PointEntityMapAdapter<XYPoint2D>, XYGeometryAdapter, PointConfiguration<>>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxMap = OrthoTreeBase<BoxEntityMapAdapter<XYBoundingBox2D>, XYGeometryAdapter, BoxConfiguration<IS_LOOSE_TREE>>;

  using QuadtreePointMapM = OrthoTreeManaged<QuadtreePointMap>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxMapCs = OrthoTreeManaged<QuadtreeBoxMap<IS_LOOSE_TREE>>;
  using QuadtreeBoxMapM = QuadtreeBoxMapCs<true>;

  using OctreePointMap = OrthoTreeBase<PointEntityMapAdapter<XYZPoint3D>, XYZGeometryAdapter, PointConfiguration<>>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxMap = OrthoTreeBase<BoxEntityMapAdapter<XYZBoundingBox3D>, XYZGeometryAdapter, BoxConfiguration<IS_LOOSE_TREE>>;

  using OcreePointMapC = OrthoTreeManaged<OctreePointMap>;
  using OctreePointMapM = OcreePointMapC;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxMapCs = OrthoTreeManaged<OctreeBoxMap<IS_LOOSE_TREE>>;
  using OctreeBoxMapM = OctreeBoxMapCs<true>;
} // namespace XYZ

namespace BasicTypesXYZ
{
  // BasicTypesXYZ::Point2D
  template<typename TArchive>
  void serialize(TArchive& ar, BasicTypesXYZ::Point2D& pt)
  {
    ar& ORTHOTREE_NVP_M(pt, x);
    ar& ORTHOTREE_NVP_M(pt, y);
  }

  // BasicTypesXYZ::Point3D
  template<typename TArchive>
  void serialize(TArchive& ar, BasicTypesXYZ::Point3D& pt)
  {
    ar& ORTHOTREE_NVP_M(pt, x);
    ar& ORTHOTREE_NVP_M(pt, y);
    ar& ORTHOTREE_NVP_M(pt, z);
  }

  // BasicTypesXYZ::BoundingBox2D
  template<typename TArchive>
  void serialize(TArchive& ar, BasicTypesXYZ::BoundingBox2D& box)
  {
    ar& ORTHOTREE_NVP_M(box, Min);
    ar& ORTHOTREE_NVP_M(box, Max);
  }

  // BasicTypesXYZ::BoundingBox3D
  template<typename TArchive>
  void serialize(TArchive& ar, BasicTypesXYZ::BoundingBox3D& box)
  {
    ar& ORTHOTREE_NVP_M(box, Min);
    ar& ORTHOTREE_NVP_M(box, Max);
  }

  // BasicTypesXYZ::Ray2D
  template<typename TArchive>
  void serialize(TArchive& ar, BasicTypesXYZ::Ray2D& ray)
  {
    ar& ORTHOTREE_NVP_M(ray, BasePoint);
    ar& ORTHOTREE_NVP_M(ray, Heading);
  }

  // BasicTypesXYZ::Ray3D
  template<typename TArchive>
  void serialize(TArchive& ar, BasicTypesXYZ::Ray3D& ray)
  {
    ar& ORTHOTREE_NVP_M(ray, BasePoint);
    ar& ORTHOTREE_NVP_M(ray, Heading);
  }

  // BasicTypesXYZ::Plane2D
  template<typename TArchive>
  void serialize(TArchive& ar, BasicTypesXYZ::Plane2D& plane)
  {
    ar& ORTHOTREE_NVP_M(plane, OrigoDistance);
    ar& ORTHOTREE_NVP_M(plane, Normal);
  }

  // BasicTypesXYZ::Plane3D
  template<typename TArchive>
  void serialize(TArchive& ar, BasicTypesXYZ::Plane3D& plane)
  {
    ar& ORTHOTREE_NVP_M(plane, OrigoDistance);
    ar& ORTHOTREE_NVP_M(plane, Normal);
  }

#if defined(ORTHOTREE_SERIALIZATION_BOOST_ARCHIVE_AVAILABLE)
  template<typename TArchive, typename T>
    requires(!OrthoTree::detail::is_cereal_archive_v<TArchive> && requires(TArchive& a, T& v) { serialize(a, v); })
  inline void serialize(TArchive& ar, T& t, const unsigned int /*version*/)
  {
    serialize(ar, t);
  }
#endif
} // namespace BasicTypesXYZ

// --- Start of Guarded Adapter: EIGEN ---
#if defined(ORTHOTREE_EIGEN_SUPPORT) || defined(EIGEN_GEOMETRY_MODULE_H)


// --- Start of Guarded Adapter: EIGEN ---
#if defined(ORTHOTREE_EIGEN_SUPPORT) || defined(EIGEN_GEOMETRY_MODULE_H)


#ifdef _MSC_VER
// Warning: std::optional + Eigen::AlignedBox: "structure was padded due to alignment specifier"
// Disable: This value will be immediately converted to another type, there is no alignment relevant instructions.
#pragma warning(push)
#pragma warning(disable : 4324)
#endif


// Override the Eigen include if your Eigen installation is in a non-standard location.
// Example: -DORTHOTREE_EIGEN_INCLUDE="<my_vendor/Eigen/Geometry>"
#ifndef ORTHOTREE_EIGEN_INCLUDE
#define ORTHOTREE_EIGEN_INCLUDE <Eigen/Geometry>
#endif

#include ORTHOTREE_EIGEN_INCLUDE

namespace OrthoTree
{
  namespace EigenAdapter
  {
    using namespace Eigen;

    template<typename TScalar, int AmbientDim>
    struct EigenBaseGeometryAdapter
    {
      using Scalar = TScalar;
      using FloatScalar = std::conditional_t<std::is_floating_point_v<Scalar>, Scalar, float>;
      using Vector = Matrix<Scalar, AmbientDim, 1>;
      using Box = AlignedBox<Scalar, AmbientDim>;
      using Ray = ParametrizedLine<Scalar, AmbientDim>;
      using Plane = Hyperplane<Scalar, AmbientDim>;

      static constexpr dim_t DIMENSION_NO = AmbientDim;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

      static Vector MakePoint() noexcept { return Vector::Zero(); }
      static Box MakeBox() noexcept { return Box(Vector::Zero(), Vector::Zero()); }

      static constexpr Scalar GetPointC(Vector const& point, dim_t dimensionID) noexcept { return point(dimensionID); }
      static constexpr void SetPointC(Vector& point, dim_t dimensionID, Scalar value) noexcept { point(dimensionID) = value; }

      static constexpr Scalar GetBoxMinC(Box const& box, dim_t dimensionID) noexcept { return box.min()(dimensionID); }
      static constexpr Scalar GetBoxMaxC(Box const& box, dim_t dimensionID) noexcept { return box.max()(dimensionID); }
      static constexpr void SetBoxMinC(Box& box, dim_t dimensionID, Scalar value) noexcept { box.min()(dimensionID) = value; }
      static constexpr void SetBoxMaxC(Box& box, dim_t dimensionID, Scalar value) noexcept { box.max()(dimensionID) = value; }

      static constexpr Vector const& GetRayDirection(Ray const& ray) noexcept { return ray.direction(); }
      static constexpr Vector const& GetRayOrigin(Ray const& ray) noexcept { return ray.origin(); }

      static constexpr Vector GetPlaneNormal(Plane const& plane) noexcept { return plane.normal(); }
      static constexpr Scalar GetPlaneOrigoDistance(Plane const& plane) noexcept { return -plane.offset(); }
    };

    template<typename TScalar, int AmbientDim>
    struct EigenGeometryAdapter : GeneralGeometryAdapter<EigenBaseGeometryAdapter<TScalar, AmbientDim>, EigenGeometryAdapter<TScalar, AmbientDim>>
    {
      using Base = EigenBaseGeometryAdapter<TScalar, AmbientDim>;

      using Scalar = Base::Scalar;
      using FloatScalar = Base::FloatScalar;
      using Vector = Base::Vector;
      using Box = Base::Box;
      using Ray = Base::Ray;
      using Plane = Base::Plane;

      static_assert(BaseGeometryAdapterConcept<Base, AmbientDim, Vector, Box, Ray, Plane, Scalar, FloatScalar>);

      static constexpr Scalar Size2(Vector const& v) noexcept { return v.squaredNorm(); }

      static constexpr FloatScalar Size(Vector const& v) noexcept
      {
        if constexpr (std::is_same_v<Scalar, FloatScalar>)
          return v.norm();
        else
          return v.template cast<FloatScalar>().norm();
      }

      static constexpr Vector Add(Vector const& v1, Vector const& v2) noexcept { return v1 + v2; }

      static constexpr Vector Subtract(Vector const& v1, Vector const& v2) noexcept { return v1 - v2; }

      static constexpr Vector Multiply(Vector const& v, FloatScalar scalarFactor) noexcept
      {
        if constexpr (std::is_same_v<Scalar, FloatScalar>)
          return v * scalarFactor;
        else
          return (v.template cast<FloatScalar>() * scalarFactor).template cast<Scalar>();
      }

      static constexpr Scalar Dot(Vector const& v1, Vector const& v2) noexcept { return v1.dot(v2); }

      static constexpr FloatScalar Distance(Vector const& v1, Vector const& v2) noexcept { return Size(v1 - v2); }

      static constexpr Scalar Distance2(Vector const& v1, Vector const& v2) noexcept { return Size2(v1 - v2); }

      static constexpr bool ArePointsEqual(Vector const& v1, Vector const& v2, FloatScalar tolerance) noexcept
      {
        if (!(tolerance >= FloatScalar(0)))
          return false;

        return static_cast<FloatScalar>(Distance2(v1, v2)) <= tolerance * tolerance;
      }

      static bool AreBoxesEqual(Box const& boxL, Box const& boxR, FloatScalar tolerance) noexcept
      {
        return ((boxL.min().template cast<FloatScalar>() - boxR.min().template cast<FloatScalar>()).cwiseAbs().array() <= tolerance).all() &&
               ((boxL.max().template cast<FloatScalar>() - boxR.max().template cast<FloatScalar>()).cwiseAbs().array() <= tolerance).all();
      }

      static constexpr bool IsNormalizedVector(Vector const& normal) noexcept
      {
        return std::abs(static_cast<FloatScalar>(Size2(normal)) - FloatScalar(1)) < FloatScalar(0.000001);
      }

      static Box GetBoxOfPoints(std::span<Vector const> const& points) noexcept
      {
        auto ext = points.size() == 0 ? Box{} : Box(points[0]);
        for (auto const& point : points)
          ext.extend(point);

        return ext;
      }

      static Box GetBoxOfBoxes(std::span<Box const> const& extents) noexcept
      {
        auto ext = extents.size() == 0 ? Box{} : extents[0];
        for (auto const& extent : extents)
          ext.extend(extent);

        return ext;
      }

      static void MoveBox(Box& box, Vector const& moveVector) noexcept { box.translate(moveVector); }

      // Get point-Hyperplane relation (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
      static constexpr PlaneRelation GetPointPlaneRelation(Vector const& point, Scalar distanceOfOrigo, Vector const& planeNormal, FloatScalar tolerance) noexcept
      {
        assert(IsNormalizedVector(planeNormal));

        auto const pointProjected = Dot(planeNormal, point);

        if (pointProjected < distanceOfOrigo - tolerance)
          return PlaneRelation::Negative;

        if (pointProjected > distanceOfOrigo + tolerance)
          return PlaneRelation::Positive;

        return PlaneRelation::Hit;
      }
    };

  } // namespace EigenAdapter
} // namespace OrthoTree


namespace Eigen
{
  using namespace OrthoTree::EigenAdapter;

  // Basic OrthoTree types
  template<typename TScalar, int AmbientDim>
  using EigenOrthoTreePointSpan =
    OrthoTree::OrthoTreeBase<OrthoTree::PointEntitySpanAdapter<Matrix<TScalar, AmbientDim, 1>>, EigenGeometryAdapter<TScalar, AmbientDim>, OrthoTree::PointConfiguration<>>;

  template<typename TScalar, int AmbientDim, bool IS_LOOSE_TREE = true>
  using EigenOrthoTreeBoxSpan =
    OrthoTree::OrthoTreeBase<OrthoTree::BoxEntitySpanAdapter<AlignedBox<TScalar, AmbientDim>>, EigenGeometryAdapter<TScalar, AmbientDim>, OrthoTree::BoxConfiguration<IS_LOOSE_TREE>>;

  template<typename TScalar, int AmbientDim, typename TContainer = std::unordered_map<OrthoTree::index_t, Matrix<TScalar, AmbientDim, 1>>>
  using EigenOrthoTreePointMap =
    OrthoTree::OrthoTreeBase<OrthoTree::PointEntityMapAdapter<Matrix<TScalar, AmbientDim, 1>, TContainer>, EigenGeometryAdapter<TScalar, AmbientDim>, OrthoTree::PointConfiguration<>>;

  template<typename TScalar, int AmbientDim, bool IS_LOOSE_TREE = true, typename TContainer = std::unordered_map<OrthoTree::index_t, AlignedBox<TScalar, AmbientDim>>>
  using EigenOrthoTreeBoxMap = OrthoTree::OrthoTreeBase<
    OrthoTree::BoxEntityMapAdapter<AlignedBox<TScalar, AmbientDim>, TContainer>,
    EigenGeometryAdapter<TScalar, AmbientDim>,
    OrthoTree::BoxConfiguration<IS_LOOSE_TREE>>;


  template<typename TScalar, int AmbientDim>
  using OrthoTreeManagedPoint = OrthoTree::OrthoTreeManaged<EigenOrthoTreePointSpan<TScalar, AmbientDim>>;

  template<typename TScalar, int AmbientDim, bool IS_LOOSE_TREE = true>
  using OrthoTreeManagedBox = OrthoTree::OrthoTreeManaged<EigenOrthoTreeBoxSpan<TScalar, AmbientDim, IS_LOOSE_TREE>>;

  template<typename TScalar, int AmbientDim, bool IS_LOOSE_TREE = true, typename TContainer = std::unordered_map<OrthoTree::index_t, Matrix<TScalar, AmbientDim, 1>>>
  using OrthoTreeManagedPointMap = OrthoTree::OrthoTreeManaged<EigenOrthoTreePointMap<TScalar, AmbientDim, TContainer>>;

  template<typename TScalar, int AmbientDim, bool IS_LOOSE_TREE = true, typename TContainer = std::unordered_map<OrthoTree::index_t, AlignedBox<TScalar, AmbientDim>>>
  using OrthoTreeManagedBoxMap = OrthoTree::OrthoTreeManaged<EigenOrthoTreeBoxMap<TScalar, AmbientDim, IS_LOOSE_TREE, TContainer>>;

  // Non-owning types
  using QuadtreePoint2f = EigenOrthoTreePointSpan<float, 2>;

  using QuadtreePoint2d = EigenOrthoTreePointSpan<double, 2>;

  using OctreePoint3f = EigenOrthoTreePointSpan<float, 3>;

  using OctreePoint3d = EigenOrthoTreePointSpan<double, 3>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBox2fs = EigenOrthoTreeBoxSpan<float, 2, IS_LOOSE_TREE>;
  using QuadtreeBox2f = QuadtreeBox2fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBox2ds = EigenOrthoTreeBoxSpan<double, 2, IS_LOOSE_TREE>;
  using QuadtreeBox2d = QuadtreeBox2ds<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBox3fs = EigenOrthoTreeBoxSpan<float, 3, IS_LOOSE_TREE>;
  using OctreeBox3f = OctreeBox3fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBox3ds = EigenOrthoTreeBoxSpan<double, 3, IS_LOOSE_TREE>;
  using OctreeBox3d = OctreeBox3ds<true>;

  // Container types
  using QuadtreePointM2f = OrthoTreeManagedPoint<float, 2>;
  using QuadtreePointMd2f = QuadtreePointM2f;

  using QuadtreePointM2d = OrthoTreeManagedPoint<double, 2>;

  using OctreePointM3f = OrthoTreeManagedPoint<float, 3>;

  using OctreePointM3d = OrthoTreeManagedPoint<double, 3>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxM2fs = OrthoTreeManagedBox<float, 2, IS_LOOSE_TREE>;
  using QuadtreeBoxM2f = QuadtreeBoxM2fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxM2ds = OrthoTreeManagedBox<double, 2, IS_LOOSE_TREE>;
  using QuadtreeBoxM2d = QuadtreeBoxM2ds<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxM3fs = OrthoTreeManagedBox<float, 3, IS_LOOSE_TREE>;
  using OctreeBoxM3f = OctreeBoxM3fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxM3ds = OrthoTreeManagedBox<double, 3, IS_LOOSE_TREE>;
  using OctreeBoxM3d = OctreeBoxM3ds<true>;


  // Map types

  // Non-owning types
  using QuadtreePointMap2f = EigenOrthoTreePointMap<float, 2>;

  using QuadtreePointMap2d = EigenOrthoTreePointMap<double, 2>;

  using OctreePointMap3f = EigenOrthoTreePointMap<float, 3>;

  using OctreePointMap3d = EigenOrthoTreePointMap<double, 3>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBox2Mapfs = EigenOrthoTreeBoxMap<float, 2, IS_LOOSE_TREE>;
  using QuadtreeBox2Mapf = QuadtreeBox2Mapfs<true>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBox2Mapds = EigenOrthoTreeBoxMap<double, 2, IS_LOOSE_TREE>;
  using QuadtreeBox2Mapd = QuadtreeBox2Mapds<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBox3Mapfs = EigenOrthoTreeBoxMap<float, 3, IS_LOOSE_TREE>;
  using OctreeBox3Mapf = OctreeBox3Mapfs<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBox3Mapds = EigenOrthoTreeBoxMap<double, 3, IS_LOOSE_TREE>;
  using OctreeBox3Mapd = OctreeBox3Mapds<true>;

  // Container types
  using QuadtreePointManagedMap2f = OrthoTreeManagedPointMap<float, 2>;

  using QuadtreePointManagedMap2d = OrthoTreeManagedPointMap<double, 2>;

  using OctreePointManagedMap3f = OrthoTreeManagedPointMap<float, 3>;

  using OctreePointManagedMap3d = OrthoTreeManagedPointMap<double, 3>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxManagedMap2fs = OrthoTreeManagedBoxMap<float, 2, IS_LOOSE_TREE>;
  using QuadtreeBoxManagedMap2f = QuadtreeBoxManagedMap2fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxManagedMap2ds = OrthoTreeManagedBoxMap<double, 2, IS_LOOSE_TREE>;
  using QuadtreeBoxManagedMap2d = QuadtreeBoxManagedMap2ds<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxManagedMap3fs = OrthoTreeManagedBoxMap<float, 3, IS_LOOSE_TREE>;
  using OctreeBoxManagedMap3f = OctreeBoxManagedMap3fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxManagedMap3ds = OrthoTreeManagedBoxMap<double, 3, IS_LOOSE_TREE>;
  using OctreeBoxManagedMap3d = OctreeBoxManagedMap3ds<true>;
} // namespace Eigen

#ifdef _MSC_VER
#pragma warning(pop)
#endif

#endif
// --- End of Guarded Adapter: EIGEN ---


namespace Eigen
{
  // Eigen::Matrix (Vector2d, Vector3d, MatrixXd, etc.)
  template<typename TArchive, typename Scalar, int Rows, int Cols, int Options, int MaxRows, int MaxCols>
  void serialize(TArchive& ar, Eigen::Matrix<Scalar, Rows, Cols, Options, MaxRows, MaxCols>& m)
  {
    if constexpr (Rows == Eigen::Dynamic || Cols == Eigen::Dynamic)
    {
      std::int64_t rows = static_cast<std::int64_t>(m.rows());
      std::int64_t cols = static_cast<std::int64_t>(m.cols());
      ar& OrthoTree::make_nvp("rows", rows);
      ar& OrthoTree::make_nvp("cols", cols);
      if (OrthoTree::is_loading_archive(ar))
      {
        if (rows < 0 || cols < 0)
          throw std::runtime_error("Negative Eigen::Matrix dimensions during deserialization");
        if constexpr (Rows != Eigen::Dynamic)
        {
          if (rows != Rows)
            throw std::runtime_error("Eigen::Matrix row count mismatch during deserialization");
        }
        if constexpr (Cols != Eigen::Dynamic)
        {
          if (cols != Cols)
            throw std::runtime_error("Eigen::Matrix col count mismatch during deserialization");
        }
        auto const uRows = static_cast<std::uint64_t>(rows);
        auto const uCols = static_cast<std::uint64_t>(cols);
        if (uRows != 0 && uCols > (std::numeric_limits<std::uint64_t>::max)() / uRows)
          throw std::runtime_error("Eigen::Matrix size overflow during deserialization");
        auto const expectedSize = uRows * uCols;
        if (
          expectedSize > static_cast<std::uint64_t>((std::numeric_limits<Eigen::Index>::max)()) ||
          expectedSize > static_cast<std::uint64_t>((std::numeric_limits<OrthoTree::serialized_size_t>::max)()))
          throw std::runtime_error("Eigen::Matrix size exceeds index limits during deserialization");

        OrthoTree::serialized_size_t size = 0;
        ar& OrthoTree::make_size_tag(size);
        if (static_cast<std::uint64_t>(size) != expectedSize)
          throw std::runtime_error("Eigen::Matrix size mismatch during deserialization");

        std::vector<Scalar> tmp;
        tmp.reserve((std::min<std::size_t>)(static_cast<std::size_t>(size), 1024));
        for (OrthoTree::serialized_size_t i = 0; i < size; ++i)
        {
          Scalar item{};
          ar & item;
          tmp.push_back(std::move(item));
        }
        m.resize(static_cast<Eigen::Index>(rows), static_cast<Eigen::Index>(cols));
        for (Eigen::Index i = 0; i < m.size(); ++i)
          m.data()[i] = std::move(tmp[static_cast<std::size_t>(i)]);
        return;
      }
    }

    OrthoTree::serialized_size_t size = static_cast<OrthoTree::serialized_size_t>(m.size());
    ar& OrthoTree::make_size_tag(size);
    if (OrthoTree::is_loading_archive(ar) && size != static_cast<OrthoTree::serialized_size_t>(m.size()))
      throw std::runtime_error("Eigen::Matrix size mismatch during deserialization");

    for (Eigen::Index i = 0; i < m.size(); ++i)
      ar & m.data()[i];
  }

  // Eigen::AlignedBox
  template<typename TArchive, typename Scalar, int Dim>
  void serialize(TArchive& ar, Eigen::AlignedBox<Scalar, Dim>& box)
  {
    ar& OrthoTree::make_nvp("min", box.min());
    ar& OrthoTree::make_nvp("max", box.max());
  }

  // Eigen::ParametrizedLine (Ray)
  template<typename TArchive, typename Scalar, int Dim>
  void serialize(TArchive& ar, Eigen::ParametrizedLine<Scalar, Dim>& ray)
  {
    ar& OrthoTree::make_nvp("origin", ray.origin());
    ar& OrthoTree::make_nvp("direction", ray.direction());
  }

  // Eigen::Hyperplane (Plane)
  template<typename TArchive, typename Scalar, int Dim>
  void serialize(TArchive& ar, Eigen::Hyperplane<Scalar, Dim>& plane)
  {
    ar& OrthoTree::make_nvp("normal", plane.normal());
    ar& OrthoTree::make_nvp("offset", plane.offset());
  }

#if defined(ORTHOTREE_SERIALIZATION_BOOST_ARCHIVE_AVAILABLE)
  template<typename TArchive, typename T>
    requires(!OrthoTree::detail::is_cereal_archive_v<TArchive> && requires(TArchive& a, T& v) { serialize(a, v); })
  inline void serialize(TArchive& ar, T& t, const unsigned int /*version*/)
  {
    serialize(ar, t);
  }
#endif
} // namespace Eigen

#endif
// --- End of Guarded Adapter: EIGEN ---


// --- Start of Guarded Adapter: GLM ---
#if defined(ORTHOTREE_GLM_SUPPORT) || defined(GLM_VERSION)


// --- Start of Guarded Adapter: GLM ---
#if defined(ORTHOTREE_GLM_SUPPORT) || defined(GLM_VERSION)


// Override the GLM include if your GLM installation is in a non-standard location.
// Example: -DORTHOTREE_GLM_INCLUDE="<my_vendor/glm/glm.hpp>"
#ifndef ORTHOTREE_GLM_INCLUDE
#define ORTHOTREE_GLM_INCLUDE <glm/glm.hpp>
#endif

#include ORTHOTREE_GLM_INCLUDE

namespace glm
{
  // Define related elements

  template<OrthoTree::dim_t DIMENSION_NO, typename TScalar>
  struct boxNd_t
  {
    vec<DIMENSION_NO, TScalar> min;
    vec<DIMENSION_NO, TScalar> max;
  };

  template<OrthoTree::dim_t DIMENSION_NO, typename TScalar>
  struct rayNd_t
  {
    vec<DIMENSION_NO, TScalar> origin;
    vec<DIMENSION_NO, TScalar> direction;
  };

  template<OrthoTree::dim_t DIMENSION_NO, typename TScalar>
  struct planeNd_t
  {
    TScalar origo_distance;            // origo_distance = dot_product(normal, any_point)
    vec<DIMENSION_NO, TScalar> normal; // should be normalized
  };

  using box2 = boxNd_t<2, float>;
  using ray2 = rayNd_t<2, float>;
  using plane2 = planeNd_t<2, float>;

  using box3 = boxNd_t<3, float>;
  using ray3 = rayNd_t<3, float>;
  using plane3 = planeNd_t<3, float>;

  using box4 = boxNd_t<4, float>;
  using ray4 = rayNd_t<4, float>;
  using plane4 = planeNd_t<4, float>;
} // namespace glm


namespace OrthoTree
{
  namespace GlmAdaptor
  {

    template<dim_t DIMENSION_NO_, typename TScalar = double>
    struct GlmBaseGeometryAdapter
    {
      using Scalar = TScalar;
      using FloatScalar = std::conditional_t<std::is_floating_point_v<TScalar>, TScalar, float>;
      using Vector = glm::vec<DIMENSION_NO_, TScalar>;
      using Box = glm::boxNd_t<DIMENSION_NO_, TScalar>;
      using Ray = glm::rayNd_t<DIMENSION_NO_, TScalar>;
      using Plane = glm::planeNd_t<DIMENSION_NO_, TScalar>;

      static constexpr dim_t DIMENSION_NO = DIMENSION_NO_;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

      static constexpr Vector MakePoint() noexcept { return {}; };
      static constexpr Box MakeBox() noexcept { return {}; };

      static constexpr TScalar GetPointC(Vector const& point, dim_t dimensionID) noexcept { return point[dimensionID]; }
      static constexpr void SetPointC(Vector& point, dim_t dimensionID, TScalar value) noexcept { point[dimensionID] = value; }

      static constexpr TScalar GetBoxMinC(Box const& box, dim_t dimensionID) noexcept { return GetPointC(box.min, dimensionID); }
      static constexpr TScalar GetBoxMaxC(Box const& box, dim_t dimensionID) noexcept { return GetPointC(box.max, dimensionID); }
      static constexpr void SetBoxMinC(Box& box, dim_t dimensionID, TScalar value) noexcept { SetPointC(box.min, dimensionID, value); }
      static constexpr void SetBoxMaxC(Box& box, dim_t dimensionID, TScalar value) noexcept { SetPointC(box.max, dimensionID, value); }

      static constexpr Vector const& GetRayDirection(Ray const& ray) noexcept { return ray.direction; }
      static constexpr Vector const& GetRayOrigin(Ray const& ray) noexcept { return ray.origin; }

      static constexpr Vector const& GetPlaneNormal(Plane const& plane) noexcept { return plane.normal; }
      static constexpr TScalar GetPlaneOrigoDistance(Plane const& plane) noexcept { return plane.origo_distance; }
    };

    template<dim_t DIMENSION_NO, typename TScalar>
    using GlmAdaptorGeneral = GeneralGeometryAdapter<GlmBaseGeometryAdapter<DIMENSION_NO, TScalar>>;

    template<dim_t DIMENSION_NO, typename TScalar>
    using GlmOrthoTreePoint =
      OrthoTreeBase<PointEntitySpanAdapter<glm::vec<DIMENSION_NO, TScalar>>, GlmAdaptorGeneral<DIMENSION_NO, TScalar>, PointConfiguration<>>;

    template<dim_t DIMENSION_NO, bool IS_LOOSE_TREE, typename TScalar>
    using GlmOrthoTreeBoundingBox =
      OrthoTreeBase<BoxEntitySpanAdapter<glm::boxNd_t<DIMENSION_NO, TScalar>>, GlmAdaptorGeneral<DIMENSION_NO, TScalar>, BoxConfiguration<IS_LOOSE_TREE>>;

    template<dim_t DIMENSION_NO, typename TScalar, typename TContainer = std::unordered_map<index_t, glm::vec<DIMENSION_NO, TScalar>>>
    using GlmOrthoTreePointMap =
      OrthoTreeBase<PointEntityMapAdapter<glm::vec<DIMENSION_NO, TScalar>, TContainer>, GlmAdaptorGeneral<DIMENSION_NO, TScalar>, PointConfiguration<>>;

    template<dim_t DIMENSION_NO, bool IS_LOOSE_TREE, typename TScalar, typename TContainer = std::unordered_map<index_t, glm::boxNd_t<DIMENSION_NO, TScalar>>>
    using GlmOrthoTreeBoundingBoxMap =
      OrthoTreeBase<BoxEntityMapAdapter<glm::boxNd_t<DIMENSION_NO, TScalar>, TContainer>, GlmAdaptorGeneral<DIMENSION_NO, TScalar>, BoxConfiguration<IS_LOOSE_TREE>>;


  } // namespace GlmAdaptor
} // namespace OrthoTree

namespace glm
{
  using namespace OrthoTree::GlmAdaptor;

  // Core types

  template<int DIMENSION_NO, typename TScalar = double>
  using orthotree_point_t = GlmOrthoTreePoint<DIMENSION_NO, TScalar>;

  using quadtree_point_d = GlmOrthoTreePoint<2, double>;
  using quadtree_point_f = GlmOrthoTreePoint<2, float>;
  using quadtree_point_i = GlmOrthoTreePoint<2, int>;
  using quadtree_point = quadtree_point_f;

  using octree_point_d = GlmOrthoTreePoint<3, double>;
  using octree_point_f = GlmOrthoTreePoint<3, float>;
  using octree_point_i = GlmOrthoTreePoint<3, int>;
  using octree_point = octree_point_f;

  using hextree_point_d = GlmOrthoTreePoint<4, double>;
  using hextree_point_f = GlmOrthoTreePoint<4, float>;
  using hextree_point_i = GlmOrthoTreePoint<4, int>;
  using hextree_point = hextree_point_f;

  template<int DIMENSION_NO, bool IS_LOOSE_TREE = true, typename TScalar = double>
  using orthotree_box_t = GlmOrthoTreeBoundingBox<DIMENSION_NO, IS_LOOSE_TREE, TScalar>;

  template<bool IS_LOOSE_TREE = true>
  using quadtree_box_ds = GlmOrthoTreeBoundingBox<2, IS_LOOSE_TREE, double>;
  using quadtree_box_d = GlmOrthoTreeBoundingBox<2, true, double>;
  using quadtree_box_f = GlmOrthoTreeBoundingBox<2, true, float>;
  using quadtree_box_i = GlmOrthoTreeBoundingBox<2, true, int>;
  using quadtree_box = quadtree_box_f;

  template<bool IS_LOOSE_TREE = true>
  using octree_box_ds = GlmOrthoTreeBoundingBox<3, IS_LOOSE_TREE, double>;
  using octree_box_d = GlmOrthoTreeBoundingBox<3, true, double>;
  using octree_box_f = GlmOrthoTreeBoundingBox<3, true, float>;
  using octree_box_i = GlmOrthoTreeBoundingBox<3, true, int>;
  using octree_box = octree_box_f;

  template<bool IS_LOOSE_TREE = true>
  using hextree_box_ds = GlmOrthoTreeBoundingBox<4, IS_LOOSE_TREE, double>;
  using hextree_box_d = GlmOrthoTreeBoundingBox<4, true, double>;
  using hextree_box_f = GlmOrthoTreeBoundingBox<4, true, float>;
  using hextree_box_i = GlmOrthoTreeBoundingBox<4, true, int>;
  using hextree_box = hextree_box_f;

  // Container types

  template<int DIMENSION_NO, typename TScalar = double>
  using orthotree_point_c_t = OrthoTree::OrthoTreeManaged<orthotree_point_t<DIMENSION_NO, TScalar>>;

  using quadtree_point_c_d = orthotree_point_c_t<2, double>;
  using quadtree_point_c_f = orthotree_point_c_t<2, float>;
  using quadtree_point_c_i = orthotree_point_c_t<2, int>;
  using quadtree_point_c = quadtree_point_c_f;

  using octree_point_c_d = orthotree_point_c_t<3, double>;
  using octree_point_c_f = orthotree_point_c_t<3, float>;
  using octree_point_c_i = orthotree_point_c_t<3, int>;
  using octree_point_c = octree_point_c_f;

  using hextree_point_c_d = orthotree_point_c_t<4, double>;
  using hextree_point_c_f = orthotree_point_c_t<4, float>;
  using hextree_point_c_i = orthotree_point_c_t<4, int>;
  using hextree_point_c = hextree_point_c_f;


  template<int DIMENSION_NO, bool IS_LOOSE_TREE = true, typename TScalar = double>
  using orthotree_box_c_t = OrthoTree::OrthoTreeManaged<orthotree_box_t<DIMENSION_NO, IS_LOOSE_TREE, TScalar>>;

  template<bool IS_LOOSE_TREE = true>
  using quadtree_box_c_ds = orthotree_box_c_t<2, IS_LOOSE_TREE, double>;
  using quadtree_box_c_d = orthotree_box_c_t<2, true, double>;
  using quadtree_box_c_f = orthotree_box_c_t<2, true, float>;
  using quadtree_box_c_i = orthotree_box_c_t<2, true, int>;
  using quadtree_box_c = quadtree_box_c_f;

  template<bool IS_LOOSE_TREE = true>
  using octree_box_c_ds = orthotree_box_c_t<3, IS_LOOSE_TREE, double>;
  using octree_box_c_d = orthotree_box_c_t<3, true, double>;
  using octree_box_c_f = orthotree_box_c_t<3, true, float>;
  using octree_box_c_i = orthotree_box_c_t<3, true, int>;
  using octree_box_c = octree_box_c_f;

  template<bool IS_LOOSE_TREE = true>
  using hextree_box_c_ds = orthotree_box_c_t<4, IS_LOOSE_TREE, double>;
  using hextree_box_c_d = orthotree_box_c_t<4, true, double>;
  using hextree_box_c_f = orthotree_box_c_t<4, true, float>;
  using hextree_box_c_i = orthotree_box_c_t<4, true, int>;
  using hextree_box_c = hextree_box_c_f;


  // Map types

  template<typename T>
  using GlmContainer = std::unordered_map<int, T>;

  //  Core types

  template<int DIMENSION_NO, typename TScalar = double>
  using orthotree_point_map_t = GlmOrthoTreePointMap<DIMENSION_NO, TScalar, GlmContainer<glm::vec<DIMENSION_NO, TScalar>>>;

  using quadtree_point_map_d = GlmOrthoTreePointMap<2, double, GlmContainer<glm::vec<2, double>>>;
  using quadtree_point_map_f = GlmOrthoTreePointMap<2, float, GlmContainer<glm::vec<2, float>>>;
  using quadtree_point_map_i = GlmOrthoTreePointMap<2, int, GlmContainer<glm::vec<2, int>>>;
  using quadtree_point_map = quadtree_point_map_f;

  using octree_point_map_d = GlmOrthoTreePointMap<3, double, GlmContainer<glm::vec<3, double>>>;
  using octree_point_map_f = GlmOrthoTreePointMap<3, float, GlmContainer<glm::vec<3, float>>>;
  using octree_point_map_i = GlmOrthoTreePointMap<3, int, GlmContainer<glm::vec<3, int>>>;
  using octree_point_map = octree_point_map_f;

  using hextree_point_map_d = GlmOrthoTreePointMap<4, double, GlmContainer<glm::vec<4, double>>>;
  using hextree_point_map_f = GlmOrthoTreePointMap<4, float, GlmContainer<glm::vec<4, float>>>;
  using hextree_point_map_i = GlmOrthoTreePointMap<4, int, GlmContainer<glm::vec<4, int>>>;
  using hextree_point_map = hextree_point_map_f;

  template<int DIMENSION_NO, bool IS_LOOSE_TREE = true, typename TScalar = double, typename TContainer = GlmContainer<glm::boxNd_t<DIMENSION_NO, TScalar>>>
  using orthotree_box_map_t = GlmOrthoTreeBoundingBoxMap<DIMENSION_NO, IS_LOOSE_TREE, TScalar, TContainer>;

  template<bool IS_LOOSE_TREE = true>
  using quadtree_box_map_ds = GlmOrthoTreeBoundingBoxMap<2, IS_LOOSE_TREE, double, GlmContainer<glm::boxNd_t<2, double>>>;
  using quadtree_box_map_d = GlmOrthoTreeBoundingBoxMap<2, true, double, GlmContainer<glm::boxNd_t<2, double>>>;
  using quadtree_box_map_f = GlmOrthoTreeBoundingBoxMap<2, true, float, GlmContainer<glm::boxNd_t<2, float>>>;
  using quadtree_box_map_i = GlmOrthoTreeBoundingBoxMap<2, true, int, GlmContainer<glm::boxNd_t<2, int>>>;
  using quadtree_box_map = quadtree_box_map_f;

  template<bool IS_LOOSE_TREE = true>
  using octree_box_map_ds = GlmOrthoTreeBoundingBoxMap<3, IS_LOOSE_TREE, double, GlmContainer<glm::boxNd_t<3, double>>>;
  using octree_box_map_d = GlmOrthoTreeBoundingBoxMap<3, true, double, GlmContainer<glm::boxNd_t<3, double>>>;
  using octree_box_map_f = GlmOrthoTreeBoundingBoxMap<3, true, float, GlmContainer<glm::boxNd_t<3, float>>>;
  using octree_box_map_i = GlmOrthoTreeBoundingBoxMap<3, true, int, GlmContainer<glm::boxNd_t<3, int>>>;
  using octree_box_map = octree_box_map_f;

  template<bool IS_LOOSE_TREE = true>
  using hextree_box_map_ds = GlmOrthoTreeBoundingBoxMap<4, IS_LOOSE_TREE, double, GlmContainer<glm::boxNd_t<4, double>>>;
  using hextree_box_map_d = GlmOrthoTreeBoundingBoxMap<4, true, double, GlmContainer<glm::boxNd_t<4, double>>>;
  using hextree_box_map_f = GlmOrthoTreeBoundingBoxMap<4, true, float, GlmContainer<glm::boxNd_t<4, float>>>;
  using hextree_box_map_i = GlmOrthoTreeBoundingBoxMap<4, true, int, GlmContainer<glm::boxNd_t<4, int>>>;
  using hextree_box_map = hextree_box_map_f;

  // Container types

  template<int DIMENSION_NO, typename TScalar = double>
  using orthotree_point_map_c_t =
    OrthoTree::OrthoTreeManaged<GlmOrthoTreePointMap<DIMENSION_NO, TScalar, GlmContainer<glm::vec<DIMENSION_NO, TScalar>>>>;

  using quadtree_point_map_c_d = orthotree_point_map_c_t<2, double>;
  using quadtree_point_map_c_f = orthotree_point_map_c_t<2, float>;
  using quadtree_point_map_c_i = orthotree_point_map_c_t<2, int>;
  using quadtree_point_map_c = quadtree_point_map_c_f;

  using octree_point_map_c_d = orthotree_point_map_c_t<3, double>;
  using octree_point_map_c_f = orthotree_point_map_c_t<3, float>;
  using octree_point_map_c_i = orthotree_point_map_c_t<3, int>;
  using octree_point_map_c = octree_point_map_c_f;

  using hextree_point_map_c_d = orthotree_point_map_c_t<4, double>;
  using hextree_point_map_c_f = orthotree_point_map_c_t<4, float>;
  using hextree_point_map_c_i = orthotree_point_map_c_t<4, int>;
  using hextree_point_map_c = hextree_point_map_c_f;


  template<int DIMENSION_NO, bool IS_LOOSE_TREE = true, typename TScalar = double>
  using orthotree_box_map_c_t =
    OrthoTree::OrthoTreeManaged<orthotree_box_map_t<DIMENSION_NO, IS_LOOSE_TREE, TScalar, GlmContainer<glm::boxNd_t<DIMENSION_NO, TScalar>>>>;

  template<bool IS_LOOSE_TREE = true>
  using quadtree_box_map_c_ds = orthotree_box_map_c_t<2, IS_LOOSE_TREE, double>;
  using quadtree_box_map_c_d = orthotree_box_map_c_t<2, true, double>;
  using quadtree_box_map_c_f = orthotree_box_map_c_t<2, true, float>;
  using quadtree_box_map_c_i = orthotree_box_map_c_t<2, true, int>;
  using quadtree_box_map_c = quadtree_box_map_c_f;

  template<bool IS_LOOSE_TREE = true>
  using octree_box_map_c_ds = orthotree_box_map_c_t<3, IS_LOOSE_TREE, double>;
  using octree_box_map_c_d = orthotree_box_map_c_t<3, true, double>;
  using octree_box_map_c_f = orthotree_box_map_c_t<3, true, float>;
  using octree_box_map_c_i = orthotree_box_map_c_t<3, true, int>;
  using octree_box_map_c = octree_box_map_c_f;

  template<bool IS_LOOSE_TREE = true>
  using hextree_box_map_c_ds = orthotree_box_map_c_t<4, IS_LOOSE_TREE, double>;
  using hextree_box_map_c_d = orthotree_box_map_c_t<4, true, double>;
  using hextree_box_map_c_f = orthotree_box_map_c_t<4, true, float>;
  using hextree_box_map_c_i = orthotree_box_map_c_t<4, true, int>;
  using hextree_box_map_c = hextree_box_map_c_f;
} // namespace glm


#endif
// --- End of Guarded Adapter: GLM ---


namespace glm
{
  // glm::vec
  template<typename TArchive, glm::length_t L, typename T, glm::qualifier Q>
  void serialize(TArchive& ar, glm::vec<L, T, Q>& v)
  {
    OrthoTree::serialized_size_t size = static_cast<OrthoTree::serialized_size_t>(L);
    ar& OrthoTree::make_size_tag(size);
    if (OrthoTree::is_loading_archive(ar) && size != static_cast<OrthoTree::serialized_size_t>(L))
      throw std::runtime_error("glm::vec size mismatch during deserialization");

    for (glm::length_t i = 0; i < L; ++i)
      ar& v[i];
  }

  // glm::boxNd_t
  template<typename TArchive, OrthoTree::dim_t DIM, typename T>
  void serialize(TArchive& ar, glm::boxNd_t<DIM, T>& box)
  {
    ar& ORTHOTREE_NVP_M(box, min);
    ar& ORTHOTREE_NVP_M(box, max);
  }

  // glm::rayNd_t
  template<typename TArchive, OrthoTree::dim_t DIM, typename T>
  void serialize(TArchive& ar, glm::rayNd_t<DIM, T>& ray)
  {
    ar& ORTHOTREE_NVP_M(ray, origin);
    ar& ORTHOTREE_NVP_M(ray, direction);
  }

  // glm::planeNd_t
  template<typename TArchive, OrthoTree::dim_t DIM, typename T>
  void serialize(TArchive& ar, glm::planeNd_t<DIM, T>& plane)
  {
    ar& ORTHOTREE_NVP_M(plane, origo_distance);
    ar& ORTHOTREE_NVP_M(plane, normal);
  }

#if defined(ORTHOTREE_SERIALIZATION_BOOST_ARCHIVE_AVAILABLE)
  template<typename TArchive, typename T>
    requires(!OrthoTree::detail::is_cereal_archive_v<TArchive> && requires(TArchive& a, T& v) { serialize(a, v); })
  inline void serialize(TArchive& ar, T& t, const unsigned int /*version*/)
  {
    serialize(ar, t);
  }
#endif
} // namespace glm

#endif
// --- End of Guarded Adapter: GLM ---


// --- Start of Guarded Adapter: BOOST ---
#if defined(ORTHOTREE_BOOST_SUPPORT) || defined(BOOST_GEOMETRY_HPP)


// --- Start of Guarded Adapter: BOOST ---
#if defined(ORTHOTREE_BOOST_SUPPORT) || defined(BOOST_GEOMETRY_HPP)


// Override the Boost Geometry include if your Boost installation is in a non-standard location.
// Example: -DORTHOTREE_BOOST_GEOMETRY_INCLUDE="<my_vendor/boost/geometry.hpp>"
#ifndef ORTHOTREE_BOOST_GEOMETRY_INCLUDE
#define ORTHOTREE_BOOST_GEOMETRY_INCLUDE <boost/geometry.hpp>
#endif

#include ORTHOTREE_BOOST_GEOMETRY_INCLUDE


namespace boost::geometry::model
{
  // Define related elements

  template<OrthoTree::dim_t DIMENSION_NO, typename TScalar>
  using pointNd_t = point<TScalar, DIMENSION_NO, boost::geometry::cs::cartesian>;

  template<OrthoTree::dim_t DIMENSION_NO, typename TScalar>
  using boxNd_t = box<pointNd_t<DIMENSION_NO, TScalar>>;

  template<OrthoTree::dim_t DIMENSION_NO, typename TScalar>
  struct rayNd_t
  {
    pointNd_t<DIMENSION_NO, TScalar> origin;
    pointNd_t<DIMENSION_NO, TScalar> direction;
  };

  template<OrthoTree::dim_t DIMENSION_NO, typename TScalar>
  struct planeNd_t
  {
    TScalar origo_distance;                  // origo_distance = dot_product(normal, any_point)
    pointNd_t<DIMENSION_NO, TScalar> normal; // should be normalized
  };
} // namespace boost::geometry::model


namespace OrthoTree
{
  namespace BoostAdaptor
  {
    template<dim_t DIMENSION_NO_, typename TScalar = double>
    struct BoostBaseGeometryAdapter
    {
      using Scalar = TScalar;
      using FloatScalar = std::conditional_t<std::is_floating_point_v<TScalar>, TScalar, float>;
      using Vector = boost::geometry::model::pointNd_t<DIMENSION_NO_, TScalar>;
      using Box = boost::geometry::model::boxNd_t<DIMENSION_NO_, TScalar>;
      using Ray = boost::geometry::model::rayNd_t<DIMENSION_NO_, TScalar>;
      using Plane = boost::geometry::model::planeNd_t<DIMENSION_NO_, TScalar>;

      static constexpr dim_t DIMENSION_NO = DIMENSION_NO_;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10.0);

      static constexpr Vector MakePoint() noexcept { return {}; };
      static constexpr Box MakeBox() noexcept { return {}; };

      static constexpr Scalar GetPointC(Vector const& point, dim_t dimensionID) noexcept
      {
        static_assert(DIMENSION_NO < 6, "For this dimension, the adaptor is not implemented. Supplement the function!");

        if constexpr (DIMENSION_NO == 1)
        {
          return point.template get<0>();
        }
        else if constexpr (DIMENSION_NO == 2)
        {
          switch (dimensionID)
          {
          case 0: return point.template get<0>();
          case 1: return point.template get<1>();
          }
        }
        else if constexpr (DIMENSION_NO == 3)
        {
          switch (dimensionID)
          {
          case 0: return point.template get<0>();
          case 1: return point.template get<1>();
          case 2: return point.template get<2>();
          }
        }
        else if constexpr (DIMENSION_NO == 4)
        {
          switch (dimensionID)
          {
          case 0: return point.template get<0>();
          case 1: return point.template get<1>();
          case 2: return point.template get<2>();
          case 3: return point.template get<3>();
          }
        }
        else
        {
          switch (dimensionID)
          {
          case 0: return point.template get<0>();
          case 1: return point.template get<1>();
          case 2: return point.template get<2>();
          case 3: return point.template get<3>();
          case 4: return point.template get<4>();
          }
        }

        assert(false);
        std::terminate();
      }


      static constexpr void SetPointC(Vector& point, dim_t dimensionID, TScalar value) noexcept
      {
        static_assert(DIMENSION_NO < 6, "For this dimension, the adaptor is not implemented. Supplement the function!");

        if constexpr (DIMENSION_NO == 1)
        {
          point.template set<0>(value);
        }
        else if constexpr (DIMENSION_NO == 2)
        {
          switch (dimensionID)
          {
          case 0: point.template set<0>(value); return;
          case 1: point.template set<1>(value); return;
          }
        }
        else if constexpr (DIMENSION_NO == 3)
        {
          switch (dimensionID)
          {
          case 0: point.template set<0>(value); return;
          case 1: point.template set<1>(value); return;
          case 2: point.template set<2>(value); return;
          }
        }
        else if constexpr (DIMENSION_NO == 4)
        {
          switch (dimensionID)
          {
          case 0: point.template set<0>(value); return;
          case 1: point.template set<1>(value); return;
          case 2: point.template set<2>(value); return;
          case 3: point.template set<3>(value); return;
          }
        }
        else
        {
          switch (dimensionID)
          {
          case 0: point.template set<0>(value); return;
          case 1: point.template set<1>(value); return;
          case 2: point.template set<2>(value); return;
          case 3: point.template set<3>(value); return;
          case 4: point.template set<4>(value); return;
          }
        }

        assert(false);
        std::terminate();
      }

      static constexpr Scalar GetBoxMinC(Box const& box, dim_t dimensionID) noexcept { return GetPointC(box.min_corner(), dimensionID); }
      static constexpr Scalar GetBoxMaxC(Box const& box, dim_t dimensionID) noexcept { return GetPointC(box.max_corner(), dimensionID); }
      static constexpr void SetBoxMinC(Box& box, dim_t dimensionID, Scalar value) noexcept { SetPointC(box.min_corner(), dimensionID, value); }
      static constexpr void SetBoxMaxC(Box& box, dim_t dimensionID, Scalar value) noexcept { SetPointC(box.max_corner(), dimensionID, value); }

      static constexpr Vector const& GetRayDirection(Ray const& ray) noexcept { return ray.direction; }
      static constexpr Vector const& GetRayOrigin(Ray const& ray) noexcept { return ray.origin; }

      static constexpr Vector const& GetPlaneNormal(Plane const& plane) noexcept { return plane.normal; }
      static constexpr Scalar GetPlaneOrigoDistance(Plane const& plane) noexcept { return plane.origo_distance; }
    };

    template<dim_t DIMENSION_NO, typename TScalar>
    using BoostGeometryAdapter = GeneralGeometryAdapter<BoostBaseGeometryAdapter<DIMENSION_NO, TScalar>>;

    template<dim_t DIMENSION_NO, typename TScalar, typename TEntityAdapter = PointEntitySpanAdapter<boost::geometry::model::pointNd_t<DIMENSION_NO, TScalar>>>
    using BoostOrthoTreePoint = OrthoTreeBase<TEntityAdapter, BoostGeometryAdapter<DIMENSION_NO, TScalar>, PointConfiguration<>>;

    template<dim_t DIMENSION_NO, bool IS_LOOSE_TREE, typename TScalar, typename TEntityAdapter = BoxEntitySpanAdapter<boost::geometry::model::boxNd_t<DIMENSION_NO, TScalar>>>
    using BoostOrthoTreeBoundingBox = OrthoTreeBase<TEntityAdapter, BoostGeometryAdapter<DIMENSION_NO, TScalar>, BoxConfiguration<IS_LOOSE_TREE>>;
  } // namespace BoostAdaptor
} // namespace OrthoTree

namespace boost::geometry
{
  using namespace OrthoTree::BoostAdaptor;

  // Core types

  template<int DIMENSION_NO, typename TScalar = double, typename TEntityAdapter = OrthoTree::PointEntitySpanAdapter<boost::geometry::model::pointNd_t<DIMENSION_NO, TScalar>>>
  using orthotree_point_t = BoostOrthoTreePoint<DIMENSION_NO, TScalar, TEntityAdapter>;

  template<
    int DIMENSION_NO,
    bool IS_LOOSE_TREE = true,
    typename TScalar = double,
    typename TEntityAdapter = OrthoTree::BoxEntitySpanAdapter<boost::geometry::model::boxNd_t<DIMENSION_NO, TScalar>>>
  using orthotree_box_t = BoostOrthoTreeBoundingBox<DIMENSION_NO, IS_LOOSE_TREE, TScalar, TEntityAdapter>;


  using quadtree_point_d = BoostOrthoTreePoint<2, double>;
  using quadtree_point_f = BoostOrthoTreePoint<2, float>;
  using quadtree_point_i = BoostOrthoTreePoint<2, int>;
  using quadtree_point = quadtree_point_d;

  using octree_point_d = BoostOrthoTreePoint<3, double>;
  using octree_point_f = BoostOrthoTreePoint<3, float>;
  using octree_point_i = BoostOrthoTreePoint<3, int>;
  using octree_point = octree_point_d;


  template<bool IS_LOOSE_TREE = true>
  using quadtree_box_ds = BoostOrthoTreeBoundingBox<2, IS_LOOSE_TREE, double>;
  using quadtree_box_d = BoostOrthoTreeBoundingBox<2, true, double>;
  using quadtree_box_f = BoostOrthoTreeBoundingBox<2, true, float>;
  using quadtree_box_i = BoostOrthoTreeBoundingBox<2, true, int>;
  using quadtree_box = quadtree_box_d;

  template<bool IS_LOOSE_TREE = true>
  using octree_box_ds = BoostOrthoTreeBoundingBox<3, IS_LOOSE_TREE, double>;
  using octree_box_d = BoostOrthoTreeBoundingBox<3, true, double>;
  using octree_box_f = BoostOrthoTreeBoundingBox<3, true, float>;
  using octree_box_i = BoostOrthoTreeBoundingBox<3, true, int>;
  using octree_box = octree_box_d;

  // Container types

  template<int DIMENSION_NO, typename TScalar = double>
  using orthotree_point_m_t = OrthoTree::OrthoTreeManaged<orthotree_point_t<DIMENSION_NO, TScalar>>;

  using quadtree_point_m_d = orthotree_point_m_t<2, double>;
  using quadtree_point_m_f = orthotree_point_m_t<2, float>;
  using quadtree_point_m_i = orthotree_point_m_t<2, int>;
  using quadtree_point_m = quadtree_point_m_d;

  using octree_point_m_d = orthotree_point_m_t<3, double>;
  using octree_point_m_f = orthotree_point_m_t<3, float>;
  using octree_point_m_i = orthotree_point_m_t<3, int>;
  using octree_point_m = octree_point_m_d;


  template<int DIMENSION_NO, bool IS_LOOSE_TREE = true, typename TScalar = double>
  using orthotree_box_m_t = OrthoTree::OrthoTreeManaged<orthotree_box_t<DIMENSION_NO, IS_LOOSE_TREE, TScalar>>;

  template<bool IS_LOOSE_TREE = true>
  using quadtree_box_m_ds = orthotree_box_m_t<2, IS_LOOSE_TREE, double>;
  using quadtree_box_m_d = orthotree_box_m_t<2, true, double>;
  using quadtree_box_m_f = orthotree_box_m_t<2, true, float>;
  using quadtree_box_m_i = orthotree_box_m_t<2, true, int>;
  using quadtree_box_m = quadtree_box_m_d;

  template<bool IS_LOOSE_TREE = true>
  using octree_box_m_ds = orthotree_box_m_t<3, IS_LOOSE_TREE, double>;
  using octree_box_m_d = orthotree_box_m_t<3, true, double>;
  using octree_box_m_f = orthotree_box_m_t<3, true, float>;
  using octree_box_m_i = orthotree_box_m_t<3, true, int>;
  using octree_box_m = octree_box_m_d;


  // Map types

  template<int DIMENSION_NO, typename TScalar>
  using pointmap_container = OrthoTree::PointEntityMapAdapter<boost::geometry::model::pointNd_t<DIMENSION_NO, TScalar>>;
  template<int DIMENSION_NO, typename TScalar>
  using boxmap_container = OrthoTree::BoxEntityMapAdapter<boost::geometry::model::boxNd_t<DIMENSION_NO, TScalar>>;

  using quadtree_point_map_d = BoostOrthoTreePoint<2, double, pointmap_container<2, double>>;
  using quadtree_point_map_f = BoostOrthoTreePoint<2, float, pointmap_container<2, float>>;
  using quadtree_point_map_i = BoostOrthoTreePoint<2, int, pointmap_container<2, int>>;
  using quadtree_point_map = quadtree_point_map_d;

  using octree_point_map_d = BoostOrthoTreePoint<3, double, pointmap_container<3, double>>;
  using octree_point_map_f = BoostOrthoTreePoint<3, float, pointmap_container<3, float>>;
  using octree_point_map_i = BoostOrthoTreePoint<3, int, pointmap_container<3, int>>;
  using octree_point_map = octree_point_map_d;


  template<bool IS_LOOSE_TREE = true>
  using quadtree_box_map_ds = BoostOrthoTreeBoundingBox<2, IS_LOOSE_TREE, double, boxmap_container<2, double>>;
  using quadtree_box_map_d = BoostOrthoTreeBoundingBox<2, true, double, boxmap_container<2, double>>;
  using quadtree_box_map_f = BoostOrthoTreeBoundingBox<2, true, float, boxmap_container<2, float>>;
  using quadtree_box_map_i = BoostOrthoTreeBoundingBox<2, true, int, boxmap_container<2, int>>;
  using quadtree_box_map = quadtree_box_map_d;

  template<bool IS_LOOSE_TREE = true>
  using octree_box_map_ds = BoostOrthoTreeBoundingBox<3, IS_LOOSE_TREE, double, boxmap_container<3, double>>;
  using octree_box_map_d = BoostOrthoTreeBoundingBox<3, true, double, boxmap_container<3, double>>;
  using octree_box_map_f = BoostOrthoTreeBoundingBox<3, true, float, boxmap_container<3, float>>;
  using octree_box_map_i = BoostOrthoTreeBoundingBox<3, true, int, boxmap_container<3, int>>;
  using octree_box_map = octree_box_map_d;

  // Container types

  template<int DIMENSION_NO, typename TScalar = double>
  using orthotree_point_map_m_t = OrthoTree::OrthoTreeManaged<orthotree_point_t<DIMENSION_NO, TScalar, pointmap_container<DIMENSION_NO, TScalar>>>;

  using quadtree_point_map_m_d = orthotree_point_map_m_t<2, double>;
  using quadtree_point_map_m_f = orthotree_point_map_m_t<2, float>;
  using quadtree_point_map_m_i = orthotree_point_map_m_t<2, int>;
  using quadtree_point_map_m = quadtree_point_map_m_d;

  using octree_point_map_m_d = orthotree_point_map_m_t<3, double>;
  using octree_point_map_m_f = orthotree_point_map_m_t<3, float>;
  using octree_point_map_m_i = orthotree_point_map_m_t<3, int>;
  using octree_point_map_m = octree_point_map_m_d;


  template<int DIMENSION_NO, bool IS_LOOSE_TREE = true, typename TScalar = double>
  using orthotree_box_map_m_t =
    OrthoTree::OrthoTreeManaged<orthotree_box_t<DIMENSION_NO, IS_LOOSE_TREE, TScalar, boxmap_container<DIMENSION_NO, TScalar>>>;

  template<bool IS_LOOSE_TREE = true>
  using quadtree_box_map_m_ds = orthotree_box_map_m_t<2, IS_LOOSE_TREE, double>;
  using quadtree_box_map_m_d = orthotree_box_map_m_t<2, true, double>;
  using quadtree_box_map_m_f = orthotree_box_map_m_t<2, true, float>;
  using quadtree_box_map_m_i = orthotree_box_map_m_t<2, true, int>;
  using quadtree_box_map_m = quadtree_box_map_m_d;

  template<bool IS_LOOSE_TREE = true>
  using octree_box_map_m_ds = orthotree_box_map_m_t<3, IS_LOOSE_TREE, double>;
  using octree_box_map_m_d = orthotree_box_map_m_t<3, true, double>;
  using octree_box_map_m_f = orthotree_box_map_m_t<3, true, float>;
  using octree_box_map_m_i = orthotree_box_map_m_t<3, true, int>;
  using octree_box_map_m = octree_box_map_m_d;
} // namespace boost::geometry

#endif
// --- End of Guarded Adapter: BOOST ---


namespace OrthoTree
{
  namespace detail
  {
    static constexpr const char* point_dimension_names[] = { "0",  "1",  "2",  "3",  "4",  "5",  "6",  "7",  "8",  "9",  "10", "11", "12",
                                                             "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25",
                                                             "26", "27", "28", "29", "30", "31", "32", "33", "34", "35", "36", "37", "38",
                                                             "39", "40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "50", "51",
                                                             "52", "53", "54", "55", "56", "57", "58", "59", "60", "61", "62", "63" };

    template<std::size_t I, typename TArchive, typename T, std::size_t D, typename CS>
    void serialize_point_dimension(TArchive& ar, boost::geometry::model::point<T, D, CS>& pt)
    {
      T val = boost::geometry::get<I>(pt);

      const char* name = "unknown";
      if constexpr (0 <= I && I < 64)
        name = point_dimension_names[I];

      ar& OrthoTree::make_nvp(name, val);

      if (OrthoTree::is_loading_archive(ar))
        boost::geometry::set<I>(pt, val);
    }

    template<typename TArchive, typename T, std::size_t D, typename CS, std::size_t... Is>
    void serialize_point_internal(TArchive& ar, boost::geometry::model::point<T, D, CS>& pt, std::index_sequence<Is...>)
    {
      (serialize_point_dimension<Is>(ar, pt), ...);
    }
  } // namespace detail
} // namespace OrthoTree

namespace boost::geometry::model
{
  // boost::geometry::model::point
  template<typename TArchive, typename T, std::size_t D, typename CS>
  void serialize(TArchive& ar, boost::geometry::model::point<T, D, CS>& pt)
  {
    OrthoTree::detail::serialize_point_internal(ar, pt, std::make_index_sequence<D>{});
  }

  // boost::geometry::model::box
  template<typename TArchive, typename Point>
  void serialize(TArchive& ar, boost::geometry::model::box<Point>& box)
  {
    ar& OrthoTree::make_nvp("min_corner", box.min_corner());
    ar& OrthoTree::make_nvp("max_corner", box.max_corner());
  }

  // boost::geometry::model::rayNd_t
  template<typename TArchive, OrthoTree::dim_t DIM, typename T>
  void serialize(TArchive& ar, boost::geometry::model::rayNd_t<DIM, T>& ray)
  {
    ar& ORTHOTREE_NVP_M(ray, origin);
    ar& ORTHOTREE_NVP_M(ray, direction);
  }

  // boost::geometry::model::planeNd_t
  template<typename TArchive, OrthoTree::dim_t DIM, typename T>
  void serialize(TArchive& ar, boost::geometry::model::planeNd_t<DIM, T>& plane)
  {
    ar& ORTHOTREE_NVP_M(plane, origo_distance);
    ar& ORTHOTREE_NVP_M(plane, normal);
  }

#if defined(ORTHOTREE_SERIALIZATION_BOOST_ARCHIVE_AVAILABLE)
  template<typename TArchive, typename T>
    requires(!OrthoTree::detail::is_cereal_archive_v<TArchive> && requires(TArchive& a, T& v) { serialize(a, v); })
  inline void serialize(TArchive& ar, T& t, const unsigned int /*version*/)
  {
    serialize(ar, t);
  }
#endif
} // namespace boost::geometry::model

#endif
// --- End of Guarded Adapter: BOOST ---


// --- Start of Guarded Adapter: CGAL ---
#if defined(ORTHOTREE_CGAL_SUPPORT) || defined(CGAL_VERSION_NR) || defined(CGAL_OCTREE_H)


// --- Start of Guarded Adapter: CGAL ---
#if defined(ORTHOTREE_CGAL_SUPPORT) || defined(CGAL_VERSION_NR) || defined(CGAL_OCTREE_H)


// Define ORTHOTREE_CGAL_INCLUDE if your CGAL installation is in a non-standard location and include the following headers manually.
// Example: -DORTHOTREE_CGAL_INCLUDE
#ifndef ORTHOTREE_CGAL_INCLUDE
#include <CGAL/Bbox_2.h>
#include <CGAL/Bbox_3.h>
#include <CGAL/Cartesian.h>
#include <CGAL/Origin.h>
#include <CGAL/Plane_3.h>
#include <CGAL/Point_2.h>
#include <CGAL/Point_3.h>
#include <CGAL/Ray_2.h>
#include <CGAL/Ray_3.h>
#include <CGAL/basic.h>
#endif

namespace CGAL
{
  // 2d Hyperplane
  struct Plane_2
  {
    double offset; // n1*x + n2*y + offset = 0
    Point_2<Cartesian<double>> normal;
  };
} // namespace CGAL


namespace OrthoTree
{
  namespace CGALAdapter
  {
    struct BaseGeometryAdapter2D
    {
      using Scalar = double;
      using FloatScalar = double;
      using Vector = CGAL::Point_2<CGAL::Cartesian<Scalar>>;
      using Box = CGAL::Bbox_2;
      using Ray = CGAL::Ray_2<CGAL::Cartesian<Scalar>>;
      using Plane = CGAL::Plane_2;

      static constexpr dim_t DIMENSION_NO = 2;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

      static Vector MakePoint() noexcept { return {}; };
      static Box MakeBox() noexcept { return {}; };

      static Scalar GetPointC(Vector const& point, dim_t dimensionID) noexcept { return point[dimensionID]; }
      static void SetPointC(Vector& point, dim_t dimensionID, Scalar value) noexcept
      {
        if (dimensionID == 0)
          point = Vector(value, point.y());
        else
          point = Vector(point.x(), value);
      }

      static Scalar GetBoxMinC(Box const& box, dim_t dimensionID) noexcept { return box.min(dimensionID); }
      static Scalar GetBoxMaxC(Box const& box, dim_t dimensionID) noexcept { return box.max(dimensionID); }
      static void SetBoxMinC(Box& box, dim_t dimensionID, Scalar value) noexcept
      {
        if (dimensionID == 0)
          box = Box(value, box.ymin(), box.xmax(), box.ymax());
        else
          box = Box(box.xmin(), value, box.xmax(), box.ymax());
      }
      static void SetBoxMaxC(Box& box, dim_t dimensionID, Scalar value) noexcept
      {
        if (dimensionID == 0)
          box = Box(box.xmin(), box.ymin(), value, box.ymax());
        else
          box = Box(box.xmin(), box.ymin(), box.xmax(), value);
      }

      static Vector GetRayDirection(Ray const& ray) noexcept
      {
        auto const direction = ray.to_vector();
        return Vector(direction.x(), direction.y());
      }
      static Vector GetRayOrigin(Ray const& ray) noexcept { return ray.source(); }

      static Vector const& GetPlaneNormal(Plane const& plane) noexcept { return plane.normal; }
      static Scalar GetPlaneOrigoDistance(Plane const& plane) noexcept { return -plane.offset; }
    };

    using CGALGeometryAdapter2D = GeneralGeometryAdapter<BaseGeometryAdapter2D>;


    struct BaseGeometryAdapter3D
    {
      using Scalar = double;
      using FloatScalar = double;
      using Vector = CGAL::Point_3<CGAL::Cartesian<Scalar>>;
      using Box = CGAL::Bbox_3;
      using Ray = CGAL::Ray_3<CGAL::Cartesian<Scalar>>;
      using Plane = CGAL::Plane_3<CGAL::Cartesian<Scalar>>;

      static constexpr dim_t DIMENSION_NO = 3;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

      static Vector MakePoint() noexcept { return {}; };
      static Box MakeBox() noexcept { return {}; };

      static Scalar GetPointC(Vector const& point, dim_t dimensionID) noexcept { return point[dimensionID]; }
      static void SetPointC(Vector& point, dim_t dimensionID, Scalar value) noexcept
      {
        switch (dimensionID)
        {
        case 0: point = Vector(value, point.y(), point.z()); return;
        case 1: point = Vector(point.x(), value, point.z()); return;
        case 2: point = Vector(point.x(), point.y(), value); return;
        }
        assert(false);
        std::terminate();
      }

      static Scalar GetBoxMinC(Box const& box, dim_t dimensionID) noexcept { return box.min(dimensionID); }
      static Scalar GetBoxMaxC(Box const& box, dim_t dimensionID) noexcept { return box.max(dimensionID); }
      static void SetBoxMinC(Box& box, dim_t dimensionID, Scalar value) noexcept
      {
        switch (dimensionID)
        {
        case 0: box = Box(value, box.ymin(), box.zmin(), box.xmax(), box.ymax(), box.zmax()); return;
        case 1: box = Box(box.xmin(), value, box.zmin(), box.xmax(), box.ymax(), box.zmax()); return;
        case 2: box = Box(box.xmin(), box.ymin(), value, box.xmax(), box.ymax(), box.zmax()); return;
        }
        assert(false);
        std::terminate();
      }

      static void SetBoxMaxC(Box& box, dim_t dimensionID, Scalar value) noexcept
      {
        switch (dimensionID)
        {
        case 0: box = Box(box.xmin(), box.ymin(), box.zmin(), value, box.ymax(), box.zmax()); return;
        case 1: box = Box(box.xmin(), box.ymin(), box.zmin(), box.xmax(), value, box.zmax()); return;
        case 2: box = Box(box.xmin(), box.ymin(), box.zmin(), box.xmax(), box.ymax(), value); return;
        }
        assert(false);
        std::terminate();
      }

      static Vector GetRayDirection(Ray const& ray) noexcept
      {
        auto const direction = ray.to_vector();
        return Vector(direction.x(), direction.y(), direction.z());
      }
      static Vector GetRayOrigin(Ray const& ray) noexcept { return ray.source(); }

      static Vector GetPlaneNormal(Plane const& plane) noexcept { return Vector(plane.a(), plane.b(), plane.c()); }
      static Scalar GetPlaneOrigoDistance(Plane const& plane) noexcept { return -plane.d(); }
    };

    using CGALGeometryAdapter3D = GeneralGeometryAdapter<BaseGeometryAdapter3D>;
  } // namespace CGALAdapter
} // namespace OrthoTree

namespace CGAL
{
  using namespace OrthoTree::CGALAdapter;

  // Core types
  using QuadtreePoint =
    OrthoTree::OrthoTreeBase<OrthoTree::PointEntitySpanAdapter<CGAL::Point_2<CGAL::Cartesian<double>>>, CGALGeometryAdapter2D, OrthoTree::PointConfiguration<>>;

  using OctreePoint =
    OrthoTree::OrthoTreeBase<OrthoTree::PointEntitySpanAdapter<CGAL::Point_3<CGAL::Cartesian<double>>>, CGALGeometryAdapter3D, OrthoTree::PointConfiguration<>>;

  template<bool IS_LOOSE_TREE>
  using QuadtreeBoxs =
    OrthoTree::OrthoTreeBase<OrthoTree::BoxEntitySpanAdapter<CGAL::Bbox_2>, CGALGeometryAdapter2D, OrthoTree::BoxConfiguration<IS_LOOSE_TREE>>;

  using QuadtreeBox = QuadtreeBoxs<true>;

  template<bool IS_LOOSE_TREE>
  using OctreeBoxs =
    OrthoTree::OrthoTreeBase<OrthoTree::BoxEntitySpanAdapter<CGAL::Bbox_3>, CGALGeometryAdapter3D, OrthoTree::BoxConfiguration<IS_LOOSE_TREE>>;

  using OctreeBox = OctreeBoxs<true>;


  // Container types

  using QuadtreePointM = OrthoTree::OrthoTreeManaged<QuadtreePoint>;
  using OctreePointM = OrthoTree::OrthoTreeManaged<OctreePoint>;

  template<bool IS_LOOSE_TREE>
  using QuadtreeBoxCs = OrthoTree::OrthoTreeManaged<QuadtreeBoxs<IS_LOOSE_TREE>>;
  using QuadtreeBoxM = QuadtreeBoxCs<true>;
  template<bool IS_LOOSE_TREE>
  using OctreeBoxCs = OrthoTree::OrthoTreeManaged<OctreeBoxs<IS_LOOSE_TREE>>;
  using OctreeBoxM = OctreeBoxCs<true>;


  // Map types

  template<typename T>
  using CGALContainer = std::unordered_map<std::size_t, T>;

  // Core types
  using QuadtreePointMap =
    OrthoTree::OrthoTreeBase<OrthoTree::PointEntityMapAdapter<CGAL::Point_2<CGAL::Cartesian<double>>>, CGALGeometryAdapter2D, OrthoTree::PointConfiguration<>>;


  using OctreePointMap =
    OrthoTree::OrthoTreeBase<OrthoTree::PointEntityMapAdapter<CGAL::Point_3<CGAL::Cartesian<double>>>, CGALGeometryAdapter3D, OrthoTree::PointConfiguration<>>;


  template<bool IS_LOOSE_TREE>
  using QuadtreeBoxsMap =
    OrthoTree::OrthoTreeBase<OrthoTree::BoxEntityMapAdapter<CGAL::Bbox_2>, CGALGeometryAdapter2D, OrthoTree::BoxConfiguration<IS_LOOSE_TREE>>;

  using QuadtreeBoxMap = QuadtreeBoxsMap<true>;

  template<bool IS_LOOSE_TREE>
  using OctreeBoxsMap =
    OrthoTree::OrthoTreeBase<OrthoTree::BoxEntityMapAdapter<CGAL::Bbox_3>, CGALGeometryAdapter3D, OrthoTree::BoxConfiguration<IS_LOOSE_TREE>>;

  using OctreeBoxMap = OctreeBoxsMap<true>;


  // Container types

  using QuadtreePointMapM = OrthoTree::OrthoTreeManaged<QuadtreePointMap>;
  using OctreePointMapM = OrthoTree::OrthoTreeManaged<OctreePointMap>;

  template<bool IS_LOOSE_TREE>
  using QuadtreeBoxMapCs = OrthoTree::OrthoTreeManaged<QuadtreeBoxsMap<IS_LOOSE_TREE>>;
  using QuadtreeBoxMapM = QuadtreeBoxMapCs<true>;
  template<bool IS_LOOSE_TREE>
  using OctreeBoxMapCs = OrthoTree::OrthoTreeManaged<OctreeBoxsMap<IS_LOOSE_TREE>>;
  using OctreeBoxMapM = OctreeBoxMapCs<true>;
} // namespace CGAL

#endif
// --- End of Guarded Adapter: CGAL ---


namespace CGAL
{
  // CGAL Point_2
  template<typename TArchive, typename R>
  void serialize(TArchive& ar, CGAL::Point_2<R>& pt)
  {
    auto x = pt.x();
    auto y = pt.y();
    ar& OrthoTree::make_nvp("x", x);
    ar& OrthoTree::make_nvp("y", y);
    if (OrthoTree::is_loading_archive(ar))
      pt = CGAL::Point_2<R>(x, y);
  }

  // CGAL Vector_2
  template<typename TArchive, typename R>
  void serialize(TArchive& ar, CGAL::Vector_2<R>& vec)
  {
    auto x = vec.x();
    auto y = vec.y();
    ar& OrthoTree::make_nvp("x", x);
    ar& OrthoTree::make_nvp("y", y);
    if (OrthoTree::is_loading_archive(ar))
      vec = CGAL::Vector_2<R>(x, y);
  }

  // CGAL Point_3
  template<typename TArchive, typename R>
  void serialize(TArchive& ar, CGAL::Point_3<R>& pt)
  {
    auto x = pt.x();
    auto y = pt.y();
    auto z = pt.z();
    ar& OrthoTree::make_nvp("x", x);
    ar& OrthoTree::make_nvp("y", y);
    ar& OrthoTree::make_nvp("z", z);
    if (OrthoTree::is_loading_archive(ar))
      pt = CGAL::Point_3<R>(x, y, z);
  }

  // CGAL Vector_3
  template<typename TArchive, typename R>
  void serialize(TArchive& ar, CGAL::Vector_3<R>& vec)
  {
    auto x = vec.x();
    auto y = vec.y();
    auto z = vec.z();
    ar& OrthoTree::make_nvp("x", x);
    ar& OrthoTree::make_nvp("y", y);
    ar& OrthoTree::make_nvp("z", z);
    if (OrthoTree::is_loading_archive(ar))
      vec = CGAL::Vector_3<R>(x, y, z);
  }

  // CGAL Bbox_2
  template<typename TArchive>
  void serialize(TArchive& ar, CGAL::Bbox_2& box)
  {
    auto xmin = box.xmin();
    auto ymin = box.ymin();
    auto xmax = box.xmax();
    auto ymax = box.ymax();
    ar& OrthoTree::make_nvp("xmin", xmin);
    ar& OrthoTree::make_nvp("ymin", ymin);
    ar& OrthoTree::make_nvp("xmax", xmax);
    ar& OrthoTree::make_nvp("ymax", ymax);
    if (OrthoTree::is_loading_archive(ar))
      box = CGAL::Bbox_2(xmin, ymin, xmax, ymax);
  }

  // CGAL Bbox_3
  template<typename TArchive>
  void serialize(TArchive& ar, CGAL::Bbox_3& box)
  {
    auto xmin = box.xmin();
    auto ymin = box.ymin();
    auto zmin = box.zmin();
    auto xmax = box.xmax();
    auto ymax = box.ymax();
    auto zmax = box.zmax();
    ar& OrthoTree::make_nvp("xmin", xmin);
    ar& OrthoTree::make_nvp("ymin", ymin);
    ar& OrthoTree::make_nvp("zmin", zmin);
    ar& OrthoTree::make_nvp("xmax", xmax);
    ar& OrthoTree::make_nvp("ymax", ymax);
    ar& OrthoTree::make_nvp("zmax", zmax);
    if (OrthoTree::is_loading_archive(ar))
      box = CGAL::Bbox_3(xmin, ymin, zmin, xmax, ymax, zmax);
  }

  // CGAL Ray_2
  template<typename TArchive, typename R>
  void serialize(TArchive& ar, CGAL::Ray_2<R>& ray)
  {
    auto source = ray.source();
    auto direction = ray.to_vector();
    ar& OrthoTree::make_nvp("source", source);
    ar& OrthoTree::make_nvp("direction", direction);
    if (OrthoTree::is_loading_archive(ar))
      ray = CGAL::Ray_2<R>(source, direction);
  }

  // CGAL Ray_3
  template<typename TArchive, typename R>
  void serialize(TArchive& ar, CGAL::Ray_3<R>& ray)
  {
    auto source = ray.source();
    auto direction = ray.to_vector();
    ar& OrthoTree::make_nvp("source", source);
    ar& OrthoTree::make_nvp("direction", direction);
    if (OrthoTree::is_loading_archive(ar))
      ray = CGAL::Ray_3<R>(source, direction);
  }

  // CGAL Plane_2 (Custom)
  template<typename TArchive>
  void serialize(TArchive& ar, CGAL::Plane_2& plane)
  {
    ar& ORTHOTREE_NVP_M(plane, offset);
    ar& ORTHOTREE_NVP_M(plane, normal);
  }

  // CGAL Plane_3
  template<typename TArchive, typename R>
  void serialize(TArchive& ar, CGAL::Plane_3<R>& plane)
  {
    auto a = plane.a();
    auto b = plane.b();
    auto c = plane.c();
    auto d = plane.d();
    ar& OrthoTree::make_nvp("a", a);
    ar& OrthoTree::make_nvp("b", b);
    ar& OrthoTree::make_nvp("c", c);
    ar& OrthoTree::make_nvp("d", d);
    if (OrthoTree::is_loading_archive(ar))
      plane = CGAL::Plane_3<R>(a, b, c, d);
  }

#if defined(ORTHOTREE_SERIALIZATION_BOOST_ARCHIVE_AVAILABLE)
  template<typename TArchive, typename T>
    requires(!OrthoTree::detail::is_cereal_archive_v<TArchive> && requires(TArchive& a, T& v) { serialize(a, v); })
  inline void serialize(TArchive& ar, T& t, const unsigned int /*version*/)
  {
    serialize(ar, t);
  }
#endif
} // namespace CGAL

#endif
// --- End of Guarded Adapter: CGAL ---


// --- Start of Guarded Adapter: UNREAL ---
#if defined(ORTHOTREE_UNREAL_SUPPORT)


// #define UNREAL_DUMMY_TYPES
// #define UNREAL_DUMMY_TYPES__SUPPRESS_ASSERTS

#ifdef UNREAL_DUMMY_TYPES

#ifdef UNREAL_DUMMY_TYPES__SUPPRESS_ASSERTS
#define ORTHOTREE_UNREAL_NOT_IMPLEMENTED
#else
#define ORTHOTREE_UNREAL_NOT_IMPLEMENTED assert(false)
#endif

namespace UnrealDummyTypes
{
  // Helper templates

  template<typename FVector_>
  struct FVectorTemplate
  {
    float Size() const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    float SizeSquared() const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    bool IsUnit(float) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return true;
    }

    static float Dist(FVector_ const&, FVector_ const&)
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    static float DistSquared(FVector_ const&, FVector_ const&)
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    static float DotProduct(FVector_ const&, FVector_ const&)
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    FVector_ operator+=(FVector_ const&) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    FVector_ operator+(FVector_ const&) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    FVector_ operator-=(FVector_ const&) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    FVector_ operator-(FVector_ const&) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    template<typename TScalar>
    FVector_ operator*=(TScalar) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    template<typename TScalar>
    FVector_ operator*(TScalar) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }
  };

  template<typename geometry_type>
  struct FVectorTemplate2 : FVectorTemplate<FVectorTemplate2<geometry_type>>
  {
    geometry_type X;
    geometry_type Y;

    constexpr FVectorTemplate2() = default;
    constexpr FVectorTemplate2(geometry_type X, geometry_type Y)
    : X(X)
    , Y(Y)
    {}
  };

  template<typename geometry_type>
  struct FVectorTemplate3 : FVectorTemplate<FVectorTemplate3<geometry_type>>
  {
    geometry_type X;
    geometry_type Y;
    geometry_type Z;

    constexpr FVectorTemplate3() = default;
    constexpr FVectorTemplate3(geometry_type X, geometry_type Y, geometry_type Z)
    : X(X)
    , Y(Y)
    , Z(Z)
    {}
  };

  template<typename FVector_>
  struct FBoxTemplate
  {
    FVector_ Min;
    FVector_ Max;
    bool IsValid = false;

    constexpr FBoxTemplate() = default;
    constexpr FBoxTemplate(FVector_&& Min, FVector_&& Max)
    : Min(Min)
    , Max(Max)
    , IsValid(true)
    {}

    constexpr FBoxTemplate(FVector_ const& Min, FVector_ const& Max)
    : Min(Min)
    , Max(Max)
    , IsValid(true)
    {}

    FVector_ GetCenter() const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return FVector_{};
    }

    FVector_ GetSize() const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return FVector_{};
    }

    float GetVolume() const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return 0.0f;
    }

    bool Intersect(FBoxTemplate const&) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return false;
    }

    bool IsInside(FBoxTemplate const&) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return false;
    }

    bool IsInside(FVector_ const&) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return false;
    }

    bool IsInsideOrOn(FVector_ const&) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return false;
    }

    FBoxTemplate Overlap(FBoxTemplate const&)
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    FBoxTemplate ExpandBy(FVector_ const& v) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }

    FBoxTemplate ShiftBy(FVector_ const& v) const
    {
      ORTHOTREE_UNREAL_NOT_IMPLEMENTED;
      return {};
    }
  };

  template<typename FVector_>
  struct FRayTemplate
  {
    FVector_ Direction;
    FVector_ Origin;
  };

  template<typename FVector_>
  struct FPlaneTemplate : public FVector_
  {
    float W;

    const FVector_& GetNormal() const { return *this; }
  };


  // Unreal types
  using int32 = int32_t;
  using int64 = int64_t;
  using FLargeWorldCoordinatesReal = double;

  using FVector2D = FVectorTemplate2<FLargeWorldCoordinatesReal>;
  using FVector2f = FVectorTemplate2<float>;

  using FVector = FVectorTemplate3<FLargeWorldCoordinatesReal>;
  using FVector3f = FVectorTemplate3<float>;
  using FVector3d = FVectorTemplate3<double>;

  using FBox = FBoxTemplate<FVector>;
  using FBox2f = FBoxTemplate<FVector2f>;
  using FBox2D = FBoxTemplate<FVector2D>;
  using FBox3f = FBoxTemplate<FVector3f>;
  using FBox3d = FBoxTemplate<FVector3d>;

  using FRay2D = FRayTemplate<FBox2D>;
  using FRay = FRayTemplate<FVector>;

  using FPlane2D = FPlaneTemplate<FVector2D>;
  using FPlane = FPlaneTemplate<FVector>;
} // namespace UnrealDummyTypes
#undef ORTHOTREE_UNREAL_NOT_IMPLEMENTED
#endif

#ifdef UNREAL_DUMMY_TYPES
using namespace UnrealDummyTypes;
#endif

namespace OrthoTree
{
  namespace UnrealAdapter
  {
    template<typename FVector2D_>
    struct FRay2DTemplate
    {
      FVector2D_ Direction;
      FVector2D_ Origin;
    };

    template<typename FGeometry_, typename FVector2D_, typename FBox2D_>
    struct UnrealBaseGeometryAdapter2D
    {
      using Scalar = FGeometry_;
      using FloatScalar = std::conditional_t<std::is_floating_point_v<FGeometry_>, FGeometry_, float>;
      using Vector = FVector2D_;
      using Box = FBox2D_;
      using Ray = FRay2DTemplate<FVector2D_>;
      using Plane = FRay2DTemplate<FVector2D_>;

      static constexpr dim_t DIMENSION_NO = 2;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

      // There is no 2d ray and plane in Unreal
      using FRay2D_ = FRay2DTemplate<FVector2D_>;
      using FPlane2D_ = FRay2DTemplate<FVector2D_>;

      static constexpr FVector2D_ MakePoint() noexcept { return FVector2D_(FGeometry_(0), FGeometry_(0)); }
      static constexpr FBox2D_ MakeBox() noexcept { return FBox2D_(MakePoint(), MakePoint()); }

      static constexpr FGeometry_ GetPointC(FVector2D_ const& pt, dim_t dimensionID)
      {
        switch (dimensionID)
        {
        case 0: return pt.X;
        case 1: return pt.Y;
        default: std::terminate();
        }
      }

      static constexpr void SetPointC(FVector2D_& pt, dim_t dimensionID, FGeometry_ value)
      {
        switch (dimensionID)
        {
        case 0: pt.X = value; break;
        case 1: pt.Y = value; break;
        default: std::terminate();
        }
      }

      static constexpr FGeometry_ GetBoxMinC(FBox2D_ const& box, dim_t dimensionID) { return GetPointC(box.Min, dimensionID); }
      static constexpr FGeometry_ GetBoxMaxC(FBox2D_ const& box, dim_t dimensionID) { return GetPointC(box.Max, dimensionID); }
      static constexpr void SetBoxMinC(FBox2D_& box, dim_t dimensionID, FGeometry_ value) { SetPointC(box.Min, dimensionID, value); }
      static constexpr void SetBoxMaxC(FBox2D_& box, dim_t dimensionID, FGeometry_ value) { SetPointC(box.Max, dimensionID, value); }

      static constexpr FVector2D_ const& GetRayDirection(FRay2D_ const& ray) noexcept { return ray.Direction; }
      static constexpr FVector2D_ const& GetRayOrigin(FRay2D_ const& ray) noexcept { return ray.Origin; }

      static constexpr FVector2D_ const& GetPlaneNormal(FPlane2D_ const& plane) noexcept { return plane.Direction; }
      static FGeometry_ GetPlaneOrigoDistance(FPlane2D_ const& plane) noexcept { return FVector2D_::DotProduct(plane.Origin, plane.Direction); }
    };


    template<typename FGeometry_, typename FVector_, typename FBox_, typename FRay_, typename FPlane_>
    struct UnrealBaseGeometryAdapter3D
    {
      using Scalar = FGeometry_;
      using FloatScalar = std::conditional_t<std::is_floating_point_v<FGeometry_>, FGeometry_, float>;
      using Vector = FVector_;
      using Box = FBox_;
      using Ray = FRay_;
      using Plane = FPlane_;

      static constexpr dim_t DIMENSION_NO = 3;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

      static constexpr FVector_ MakePoint() noexcept { return FVector_(FGeometry_(0), FGeometry_(0), FGeometry_(0)); }
      static constexpr FGeometry_ GetPointC(FVector_ const& v, dim_t dimensionID)
      {
        switch (dimensionID)
        {
        case 0: return v.X;
        case 1: return v.Y;
        case 2: return v.Z;
        default: assert(false); std::terminate();
        }
      }

      static constexpr void SetPointC(FVector_& v, dim_t dimensionID, FGeometry_ value)
      {
        switch (dimensionID)
        {
        case 0: v.X = value; break;
        case 1: v.Y = value; break;
        case 2: v.Z = value; break;
        default: assert(false); std::terminate();
        }
      }

      static constexpr FBox_ MakeBox() noexcept { return FBox_(MakePoint(), MakePoint()); }
      static constexpr FGeometry_ GetBoxMinC(FBox_ const& box, dim_t dimensionID) { return GetPointC(box.Min, dimensionID); }
      static constexpr FGeometry_ GetBoxMaxC(FBox_ const& box, dim_t dimensionID) { return GetPointC(box.Max, dimensionID); }
      static constexpr void SetBoxMinC(FBox_& box, dim_t dimensionID, FGeometry_ value) { SetPointC(box.Min, dimensionID, value); }
      static constexpr void SetBoxMaxC(FBox_& box, dim_t dimensionID, FGeometry_ value) { SetPointC(box.Max, dimensionID, value); }

      static constexpr FVector_ const& GetRayDirection(FRay_ const& ray) noexcept { return ray.Direction; }
      static constexpr FVector_ const& GetRayOrigin(FRay_ const& ray) noexcept { return ray.Origin; }

      static constexpr FVector_ const& GetPlaneNormal(FPlane_ const& plane) noexcept { return plane.GetNormal(); }
      static constexpr FGeometry_ GetPlaneOrigoDistance(FPlane_ const& plane) noexcept { return FGeometry_(plane.W); }
    };

    template<typename TUnrealBaseGeometryAdapter>
    struct UnrealGeometryAdapter : GeneralGeometryAdapter<TUnrealBaseGeometryAdapter, UnrealGeometryAdapter<TUnrealBaseGeometryAdapter>>
    {
      using Base = TUnrealBaseGeometryAdapter;

      using Scalar = Base::Scalar;
      using FloatScalar = Base::FloatScalar;
      using Vector = Base::Vector;
      using Box = Base::Box;
      using Ray = Base::Ray;
      using Plane = Base::Plane;

      static constexpr dim_t DIMENSION_NO = Base::DIMENSION_NO;

      static_assert(BaseGeometryAdapterConcept<Base, DIMENSION_NO, Vector, Box, Ray, Plane, Scalar, FloatScalar>);

      static constexpr Scalar Size2(Vector const& v) noexcept { return v.SizeSquared(); }

      static constexpr FloatScalar Size(Vector const& point) noexcept { return static_cast<FloatScalar>(point.Size()); }

      static constexpr Vector Add(Vector const& v1, Vector const& v2) noexcept { return v1 + v2; }

      static constexpr Vector Subtract(Vector const& v1, Vector const& v2) noexcept { return v1 - v2; }

      static constexpr Vector Multiply(Vector const& v, FloatScalar scalarFactor) noexcept
      {
        if constexpr (std::is_floating_point_v<Scalar>)
          return v * static_cast<Scalar>(scalarFactor);
        else
          return GeneralGeometryAdapter<TUnrealBaseGeometryAdapter, UnrealGeometryAdapter<TUnrealBaseGeometryAdapter>>::Multiply(v, scalarFactor);
      }

      static constexpr Scalar Dot(Vector const& v1, Vector const& v2) noexcept { return Vector::DotProduct(v1, v2); }

      static constexpr FloatScalar Distance(Vector const& v1, Vector const& v2) noexcept { return static_cast<FloatScalar>(Vector::Dist(v1, v2)); }

      static constexpr Scalar Distance2(Vector const& v1, Vector const& v2) noexcept { return Vector::DistSquared(v1, v2); }

      static constexpr bool ArePointsEqual(Vector const& v1, Vector const& v2, FloatScalar tolerance) noexcept
      {
        return Distance2(v1, v2) <= tolerance * tolerance;
      }

      static constexpr bool IsNormalizedVector(Vector const& normal) noexcept { return normal.IsUnit(0.000001f); }

      static constexpr bool IsAlmostEqual(FloatScalar lhs, FloatScalar rhs, FloatScalar tolerance) noexcept
      {
        return std::abs(lhs - rhs) <= tolerance;
      }

      static Box GetBoxOfPoints(std::span<Vector const> const& points) noexcept
      {
        auto ext = points.size() == 0 ? Box{} : Box(points[0], points[0]);
        for (auto const& point : points)
        {
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            if (Base::GetBoxMinC(ext, dimensionID) > Base::GetPointC(point, dimensionID))
              Base::SetBoxMinC(ext, dimensionID, Base::GetPointC(point, dimensionID));

            if (Base::GetBoxMaxC(ext, dimensionID) < Base::GetPointC(point, dimensionID))
              Base::SetBoxMaxC(ext, dimensionID, Base::GetPointC(point, dimensionID));
          }
        }
        return ext;
      }

      static Box GetBoxOfBoxes(std::span<Box const> const& extents) noexcept
      {
        if (extents.size() == 0)
          return {};

        auto ext = extents[0];
        for (auto const& e : extents)
        {
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            if (Base::GetBoxMinC(ext, dimensionID) > Base::GetBoxMinC(e, dimensionID))
              Base::SetBoxMinC(ext, dimensionID, Base::GetBoxMinC(e, dimensionID));

            if (Base::GetBoxMaxC(ext, dimensionID) < Base::GetBoxMaxC(e, dimensionID))
              Base::SetBoxMaxC(ext, dimensionID, Base::GetBoxMaxC(e, dimensionID));
          }
        }

        return ext;
      }

      static void MoveBox(Box& box, Vector const& moveVector) noexcept { box = box.ShiftBy(moveVector); }
    };


    template<typename FGeometry_, typename FVector2D_, typename FBox2D_>
    using UnrealGeometryAdapter2D = UnrealGeometryAdapter<UnrealBaseGeometryAdapter2D<FGeometry_, FVector2D_, FBox2D_>>;

    template<typename FGeometry_, typename FVector_, typename FBox_, typename FRay_, typename FPlane_>
    using UnrealGeometryAdapter3D = UnrealGeometryAdapter<UnrealBaseGeometryAdapter3D<FGeometry_, FVector_, FBox_, FRay_, FPlane_>>;


    // Templates for point types

    template<typename FGeometry_, typename FVector_, typename FBox_>
    using QuadtreePointTemplate =
      OrthoTreeBase<PointEntitySpanAdapter<FVector_>, UnrealGeometryAdapter2D<FGeometry_, FVector_, FBox_>, PointConfiguration<>>;

    template<typename FGeometry_, typename FVector_, typename FBox_, typename FRay_, typename FPlane_>
    using OctreePointTemplate =
      OrthoTreeBase<PointEntitySpanAdapter<FVector_>, UnrealGeometryAdapter3D<FGeometry_, FVector_, FBox_, FRay_, FPlane_>, PointConfiguration<>>;

    template<typename FGeometry_, typename FVector_, typename FBox_, typename TContainer_ = std::unordered_map<index_t, FVector_>>
    using QuadtreePointMapTemplate =
      OrthoTreeBase<PointEntityMapAdapter<FVector_, TContainer_>, UnrealGeometryAdapter2D<FGeometry_, FVector_, FBox_>, PointConfiguration<>>;

    template<typename FGeometry_, typename FVector_, typename FBox_, typename FRay_, typename FPlane_, typename TContainer_ = std::unordered_map<index_t, FVector_>>
    using OctreePointMapTemplate =
      OrthoTreeBase<PointEntityMapAdapter<FVector_, TContainer_>, UnrealGeometryAdapter3D<FGeometry_, FVector_, FBox_, FRay_, FPlane_>, PointConfiguration<>>;

    // Templates for box types

    template<typename FGeometry_, typename FVector_, typename FBox_, bool IS_LOOSE_TREE = true>
    using QuadtreeBoxTemplate =
      OrthoTreeBase<BoxEntitySpanAdapter<FBox_>, UnrealGeometryAdapter2D<FGeometry_, FVector_, FBox_>, BoxConfiguration<IS_LOOSE_TREE>>;

    template<typename FGeometry_, typename FVector_, typename FBox_, typename FRay_, typename FPlane_, bool IS_LOOSE_TREE = true>
    using OctreeBoxTemplate =
      OrthoTreeBase<BoxEntitySpanAdapter<FBox_>, UnrealGeometryAdapter3D<FGeometry_, FVector_, FBox_, FRay_, FPlane_>, BoxConfiguration<IS_LOOSE_TREE>>;

    template<typename FGeometry_, typename FVector_, typename FBox_, bool IS_LOOSE_TREE = true, typename TContainer_ = std::unordered_map<index_t, FBox_>>
    using QuadtreeBoxMapTemplate =
      OrthoTreeBase<BoxEntityMapAdapter<FBox_, TContainer_>, UnrealGeometryAdapter2D<FGeometry_, FVector_, FBox_>, BoxConfiguration<IS_LOOSE_TREE>>;

    template<typename FGeometry_, typename FVector_, typename FBox_, typename FRay_, typename FPlane_, bool IS_LOOSE_TREE = true, typename TContainer_ = std::unordered_map<index_t, FBox_>>
    using OctreeBoxMapTemplate =
      OrthoTreeBase<BoxEntityMapAdapter<FBox_, TContainer_>, UnrealGeometryAdapter3D<FGeometry_, FVector_, FBox_, FRay_, FPlane_>, BoxConfiguration<IS_LOOSE_TREE>>;

  } // namespace UnrealAdapter
} // namespace OrthoTree


// Orthotree Core Types
using FLargeWorldCoordinatesReal = double;

using FQuadtreePoint = OrthoTree::UnrealAdapter::QuadtreePointTemplate<FLargeWorldCoordinatesReal, FVector2D, FBox2D>;
using FQuadtreePoint2D = FQuadtreePoint;
using FQuadtreePoint2f = OrthoTree::UnrealAdapter::QuadtreePointTemplate<float, FVector2f, FBox2f>;

using FOctreePoint = OrthoTree::UnrealAdapter::OctreePointTemplate<FLargeWorldCoordinatesReal, FVector, FBox, FRay, FPlane>;
using FOctreePoint3d = OrthoTree::UnrealAdapter::OctreePointTemplate<double, FVector3d, FBox3d, FRay, FPlane>;
using FOctreePoint3f = OrthoTree::UnrealAdapter::OctreePointTemplate<float, FVector3f, FBox3f, FRay, FPlane>;


template<bool IS_LOOSE_TREE = true>
using FQuadtreeBoxs = OrthoTree::UnrealAdapter::QuadtreeBoxTemplate<FLargeWorldCoordinatesReal, FVector2D, FBox2D, IS_LOOSE_TREE>;
using FQuadtreeBox = FQuadtreeBoxs<true>;

template<bool IS_LOOSE_TREE = true>
using FQuadtreeBox2Ds = FQuadtreeBoxs<IS_LOOSE_TREE>;
using FQuadtreeBox2D = FQuadtreeBox;

template<bool IS_LOOSE_TREE = true>
using FQuadtreeBox2fs = OrthoTree::UnrealAdapter::QuadtreeBoxTemplate<float, FVector2f, FBox2f, IS_LOOSE_TREE>;
using FQuadtreeBox2f = OrthoTree::UnrealAdapter::QuadtreeBoxTemplate<float, FVector2f, FBox2f, true>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBoxs = OrthoTree::UnrealAdapter::OctreeBoxTemplate<FLargeWorldCoordinatesReal, FVector, FBox, FRay, FPlane, IS_LOOSE_TREE>;
using FOctreeBox = OrthoTree::UnrealAdapter::OctreeBoxTemplate<FLargeWorldCoordinatesReal, FVector, FBox, FRay, FPlane, true>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBox3ds = OrthoTree::UnrealAdapter::OctreeBoxTemplate<double, FVector3d, FBox3d, FRay, FPlane, IS_LOOSE_TREE>;
using FOctreeBox3d = OrthoTree::UnrealAdapter::OctreeBoxTemplate<double, FVector3d, FBox3d, FRay, FPlane, true>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBox3fs = OrthoTree::UnrealAdapter::OctreeBoxTemplate<float, FVector3f, FBox3f, FRay, FPlane, IS_LOOSE_TREE>;
using FOctreeBox3f = OrthoTree::UnrealAdapter::OctreeBoxTemplate<float, FVector3f, FBox3f, FRay, FPlane, true>;


// Orthotree Container Types

using FQuadtreePointC = OrthoTree::OrthoTreeManaged<FQuadtreePoint>;
using FQuadtreePoint2DC = FQuadtreePointC;
using FQuadtreePoint2fC = OrthoTree::OrthoTreeManaged<FQuadtreePoint2f>;

using FOctreePointC = OrthoTree::OrthoTreeManaged<FOctreePoint>;
using FOctreePoint3dC = OrthoTree::OrthoTreeManaged<FOctreePoint3d>;
using FOctreePoint3fC = OrthoTree::OrthoTreeManaged<FOctreePoint3f>;

template<bool IS_LOOSE_TREE = true>
using FQuadtreeBoxCs = OrthoTree::OrthoTreeManaged<FQuadtreeBoxs<IS_LOOSE_TREE>>;
using FQuadtreeBoxC = FQuadtreeBoxCs<true>;

template<bool IS_LOOSE_TREE = true>
using FQuadtreeBox2DCs = OrthoTree::OrthoTreeManaged<FQuadtreeBox2Ds<IS_LOOSE_TREE>>;
using FQuadtreeBox2DC = FQuadtreeBox2DCs<true>;

template<bool IS_LOOSE_TREE = true>
using FQuadtreeBox2fCs = OrthoTree::OrthoTreeManaged<FQuadtreeBox2fs<IS_LOOSE_TREE>>;
using FQuadtreeBox2fC = FQuadtreeBox2fCs<true>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBoxCs = OrthoTree::OrthoTreeManaged<FOctreeBoxs<IS_LOOSE_TREE>>;
using FOctreeBoxC = FOctreeBoxCs<true>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBox3dCs = OrthoTree::OrthoTreeManaged<FOctreeBox3ds<IS_LOOSE_TREE>>;
using FOctreeBox3dC = FOctreeBox3dCs<true>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBox3fCs = OrthoTree::OrthoTreeManaged<FOctreeBox3fs<IS_LOOSE_TREE>>;
using FOctreeBox3fC = FOctreeBox3fCs<true>;


template<typename T>
using FContainer = std::unordered_map<int, T>;

using FQuadtreePointMap = OrthoTree::UnrealAdapter::QuadtreePointMapTemplate<FLargeWorldCoordinatesReal, FVector2D, FBox2D, FContainer<FVector2D>>;
using FQuadtreePointMap2D = FQuadtreePointMap;
using FQuadtreePointMap2f = OrthoTree::UnrealAdapter::QuadtreePointMapTemplate<float, FVector2f, FBox2f, FContainer<FVector2f>>;

using FOctreePointMap = OrthoTree::UnrealAdapter::OctreePointMapTemplate<FLargeWorldCoordinatesReal, FVector, FBox, FRay, FPlane, FContainer<FVector>>;
using FOctreePointMap3d = OrthoTree::UnrealAdapter::OctreePointMapTemplate<double, FVector3d, FBox3d, FRay, FPlane, FContainer<FVector3d>>;
using FOctreePointMap3f = OrthoTree::UnrealAdapter::OctreePointMapTemplate<float, FVector3f, FBox3f, FRay, FPlane, FContainer<FVector3f>>;


template<bool IS_LOOSE_TREE = true>
using FQuadtreeBoxsMap =
  OrthoTree::UnrealAdapter::QuadtreeBoxMapTemplate<FLargeWorldCoordinatesReal, FVector2D, FBox2D, IS_LOOSE_TREE, FContainer<FBox2D>>;
using FQuadtreeBoxMap = FQuadtreeBoxsMap<true>;

template<bool IS_LOOSE_TREE = true>
using FQuadtreeBoxMap2Ds = FQuadtreeBoxsMap<IS_LOOSE_TREE>;
using FQuadtreeBoxMap2D = FQuadtreeBoxMap;

template<bool IS_LOOSE_TREE = true>
using FQuadtreeBoxMap2fs = OrthoTree::UnrealAdapter::QuadtreeBoxMapTemplate<float, FVector2f, FBox2f, IS_LOOSE_TREE, FContainer<FBox2f>>;
using FQuadtreeBoxMap2f = OrthoTree::UnrealAdapter::QuadtreeBoxMapTemplate<float, FVector2f, FBox2f, true, FContainer<FBox2f>>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBoxsMap =
  OrthoTree::UnrealAdapter::OctreeBoxMapTemplate<FLargeWorldCoordinatesReal, FVector, FBox, FRay, FPlane, IS_LOOSE_TREE, FContainer<FBox>>;
using FOctreeBoxMap = OrthoTree::UnrealAdapter::OctreeBoxMapTemplate<FLargeWorldCoordinatesReal, FVector, FBox, FRay, FPlane, true, FContainer<FBox>>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBoxMap3ds = OrthoTree::UnrealAdapter::OctreeBoxMapTemplate<double, FVector3d, FBox3d, FRay, FPlane, IS_LOOSE_TREE, FContainer<FBox3d>>;
using FOctreeBoxMap3d = OrthoTree::UnrealAdapter::OctreeBoxMapTemplate<double, FVector3d, FBox3d, FRay, FPlane, true, FContainer<FBox3d>>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBoxMap3fs = OrthoTree::UnrealAdapter::OctreeBoxMapTemplate<float, FVector3f, FBox3f, FRay, FPlane, IS_LOOSE_TREE, FContainer<FBox3f>>;
using FOctreeBoxMap3f = OrthoTree::UnrealAdapter::OctreeBoxMapTemplate<float, FVector3f, FBox3f, FRay, FPlane, true, FContainer<FBox3f>>;


using FQuadtreePointMapC = OrthoTree::OrthoTreeManaged<FQuadtreePointMap>;
using FQuadtreePointMap2DC = FQuadtreePointMapC;
using FQuadtreePointMap2fC = OrthoTree::OrthoTreeManaged<FQuadtreePointMap2f>;

using FOctreePointMapC = OrthoTree::OrthoTreeManaged<FOctreePointMap>;
using FOctreePointMap3dC = OrthoTree::OrthoTreeManaged<FOctreePointMap3d>;
using FOctreePointMap3fC = OrthoTree::OrthoTreeManaged<FOctreePointMap3f>;

template<bool IS_LOOSE_TREE = true>
using FQuadtreeBoxMapCs = OrthoTree::OrthoTreeManaged<FQuadtreeBoxsMap<IS_LOOSE_TREE>>;
using FQuadtreeBoxMapC = FQuadtreeBoxMapCs<true>;

template<bool IS_LOOSE_TREE = true>
using FQuadtreeBoxMap2DCs = OrthoTree::OrthoTreeManaged<FQuadtreeBoxMap2Ds<IS_LOOSE_TREE>>;
using FQuadtreeBoxMap2DC = FQuadtreeBoxMap2DCs<true>;

template<bool IS_LOOSE_TREE = true>
using FQuadtreeBoxMap2fCs = OrthoTree::OrthoTreeManaged<FQuadtreeBoxMap2fs<IS_LOOSE_TREE>>;
using FQuadtreeBoxMap2fC = FQuadtreeBoxMap2fCs<true>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBoxMapCs = OrthoTree::OrthoTreeManaged<FOctreeBoxsMap<IS_LOOSE_TREE>>;
using FOctreeBoxMapC = FOctreeBoxMapCs<true>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBoxMap3dCs = OrthoTree::OrthoTreeManaged<FOctreeBoxMap3ds<IS_LOOSE_TREE>>;
using FOctreeBoxMap3dC = FOctreeBoxMap3dCs<true>;

template<bool IS_LOOSE_TREE = true>
using FOctreeBoxMap3fCs = OrthoTree::OrthoTreeManaged<FOctreeBoxMap3fs<IS_LOOSE_TREE>>;
using FOctreeBoxMap3fC = FOctreeBoxMap3fCs<true>;

#endif
// --- End of Guarded Adapter: UNREAL ---


// --- Start of Guarded Adapter: UNIGINE ---
#if defined(ORTHOTREE_UNIGINE_SUPPORT)


// UNIGINE Engine adapter. Tree aliases are exported into Unigine::Math.
// Points: vec2, dvec2, ivec2, vec3, dvec3, ivec3, Vec3. Boxes: BoundBox, WorldBoundBox; BoundBoxND for 2D, double and integer types.
// PlaneND::distance = dot(normal, point on plane), i.e. -w of a vec4 plane.
// Include overrides: ORTHOTREE_UNIGINE_MATHLIB_INCLUDE, ORTHOTREE_UNIGINE_BOUNDS_INCLUDE.
// UNIGINE_DUMMY_TYPES: stand-in types for testing without the SDK.


#ifdef UNIGINE_DUMMY_TYPES

namespace Unigine
{
  namespace Math
  {
    // Used API subset: zero-initialized default, per-component constructor, operator[](int)
    template<typename TScalar, int DIMENSION_NO>
    struct DummyVector
    {
      TScalar v[DIMENSION_NO] = {};

      constexpr DummyVector() noexcept = default;

      template<typename... TArgs>
        requires(sizeof...(TArgs) == DIMENSION_NO && (std::is_arithmetic_v<TArgs> && ...))
      constexpr DummyVector(TArgs... args) noexcept
      : v{ static_cast<TScalar>(args)... }
      {}

      constexpr TScalar& operator[](int i) noexcept { return v[i]; }
      constexpr TScalar operator[](int i) const noexcept { return v[i]; }
    };

    using vec2 = DummyVector<float, 2>;
    using dvec2 = DummyVector<double, 2>;
    using ivec2 = DummyVector<int, 2>;
    using vec3 = DummyVector<float, 3>;
    using dvec3 = DummyVector<double, 3>;
    using ivec3 = DummyVector<int, 3>;

#ifdef UNIGINE_DOUBLE
    using Scalar = double;
    using Vec3 = dvec3;
#else
    using Scalar = float;
    using Vec3 = vec3;
#endif
  } // namespace Math

  template<typename TVector>
  struct DummyBoundBox
  {
    // Invalid by default, as in UNIGINE
    static constexpr float INF = std::numeric_limits<float>::infinity();
    TVector minimum = TVector(INF, INF, INF);
    TVector maximum = TVector(-INF, -INF, -INF);

    constexpr DummyBoundBox() noexcept = default;
    constexpr DummyBoundBox(TVector const& minimum_, TVector const& maximum_) noexcept
    : minimum(minimum_)
    , maximum(maximum_)
    {}
  };

  using BoundBox = DummyBoundBox<Math::vec3>;
  using WorldBoundBox = DummyBoundBox<Math::Vec3>;
} // namespace Unigine

#else // UNIGINE_DUMMY_TYPES

#ifndef ORTHOTREE_UNIGINE_MATHLIB_INCLUDE
#define ORTHOTREE_UNIGINE_MATHLIB_INCLUDE <UnigineMathLib.h>
#endif

#ifndef ORTHOTREE_UNIGINE_BOUNDS_INCLUDE
#define ORTHOTREE_UNIGINE_BOUNDS_INCLUDE <UnigineMathLibBounds.h>
#endif

#include ORTHOTREE_UNIGINE_MATHLIB_INCLUDE
#include ORTHOTREE_UNIGINE_BOUNDS_INCLUDE

#endif // UNIGINE_DUMMY_TYPES


namespace OrthoTree
{
  namespace UnigineAdapter
  {
    template<typename TVector>
    using ScalarOf = std::remove_cvref_t<decltype(std::declval<TVector const&>()[0])>;

    template<typename TVector>
    using FloatScalarOf = std::conditional_t<std::is_floating_point_v<ScalarOf<TVector>>, ScalarOf<TVector>, float>;


    // Types missing from the UNIGINE math library

    // Same fields as Unigine::BoundBox
    template<typename TVector>
    struct BoundBoxND
    {
      TVector minimum;
      TVector maximum;
    };

    template<typename TVector>
    struct RayND
    {
      TVector point;
      TVector direction; // should be normalized
    };

    template<typename TVector>
    struct PlaneND
    {
      TVector normal;             // should be normalized
      ScalarOf<TVector> distance; // dot(normal, point on plane)
    };

    // Helper types of the 2D and integer trees, and of the ray/plane queries.
    // Suffix: f - float (vec*), d - double (dvec*), i - int (ivec*)

    using BoundBox2f = BoundBoxND<Unigine::Math::vec2>;
    using BoundBox2d = BoundBoxND<Unigine::Math::dvec2>;
    using BoundBox2i = BoundBoxND<Unigine::Math::ivec2>;
    using BoundBox3f = BoundBoxND<Unigine::Math::vec3>;
    using BoundBox3d = BoundBoxND<Unigine::Math::dvec3>;
    using BoundBox3i = BoundBoxND<Unigine::Math::ivec3>;

    using Ray2f = RayND<Unigine::Math::vec2>;
    using Ray2d = RayND<Unigine::Math::dvec2>;
    using Ray2i = RayND<Unigine::Math::ivec2>;
    using Ray3f = RayND<Unigine::Math::vec3>;
    using Ray3d = RayND<Unigine::Math::dvec3>;
    using Ray3i = RayND<Unigine::Math::ivec3>;

    using Plane2f = PlaneND<Unigine::Math::vec2>;
    using Plane2d = PlaneND<Unigine::Math::dvec2>;
    using Plane2i = PlaneND<Unigine::Math::ivec2>;
    using Plane3f = PlaneND<Unigine::Math::vec3>;
    using Plane3d = PlaneND<Unigine::Math::dvec3>;
    using Plane3i = PlaneND<Unigine::Math::ivec3>;

    // Precision follows UNIGINE_DOUBLE, as Vec3 and WorldBoundBox
    using WorldRay = RayND<Unigine::Math::Vec3>;
    using WorldPlane = PlaneND<Unigine::Math::Vec3>;

    // TVector: operator[](int); TBox: `minimum` and `maximum` fields
    template<dim_t DIMENSION_NO_, typename TVector, typename TBox, typename TRay = RayND<TVector>, typename TPlane = PlaneND<TVector>>
    struct UnigineBaseGeometryAdapter
    {
      using Scalar = ScalarOf<TVector>;
      using FloatScalar = FloatScalarOf<TVector>;
      using Vector = TVector;
      using Box = TBox;
      using Ray = TRay;
      using Plane = TPlane;

      static constexpr dim_t DIMENSION_NO = DIMENSION_NO_;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

      static constexpr Vector MakePoint() noexcept { return Vector{}; }
      static constexpr Box MakeBox() noexcept { return Box{ MakePoint(), MakePoint() }; }

      static constexpr Scalar GetPointC(Vector const& point, dim_t dimensionID) noexcept { return point[int(dimensionID)]; }
      static constexpr void SetPointC(Vector& point, dim_t dimensionID, Scalar value) noexcept { point[int(dimensionID)] = value; }

      static constexpr Scalar GetBoxMinC(Box const& box, dim_t dimensionID) noexcept { return GetPointC(box.minimum, dimensionID); }
      static constexpr Scalar GetBoxMaxC(Box const& box, dim_t dimensionID) noexcept { return GetPointC(box.maximum, dimensionID); }
      static constexpr void SetBoxMinC(Box& box, dim_t dimensionID, Scalar value) noexcept { SetPointC(box.minimum, dimensionID, value); }
      static constexpr void SetBoxMaxC(Box& box, dim_t dimensionID, Scalar value) noexcept { SetPointC(box.maximum, dimensionID, value); }

      static constexpr Vector const& GetRayDirection(Ray const& ray) noexcept { return ray.direction; }
      static constexpr Vector const& GetRayOrigin(Ray const& ray) noexcept { return ray.point; }

      static constexpr Vector const& GetPlaneNormal(Plane const& plane) noexcept { return plane.normal; }
      static constexpr Scalar GetPlaneOrigoDistance(Plane const& plane) noexcept { return plane.distance; }
    };

    template<dim_t DIMENSION_NO, typename TVector, typename TBox>
    using UnigineGeometryAdapter = GeneralGeometryAdapter<UnigineBaseGeometryAdapter<DIMENSION_NO, TVector, TBox>>;


    // Tree templates

    template<dim_t DIMENSION_NO, typename TVector, typename TBox>
    using UnigineOrthoTreePoint =
      OrthoTreeBase<PointEntitySpanAdapter<TVector>, UnigineGeometryAdapter<DIMENSION_NO, TVector, TBox>, PointConfiguration<>>;

    template<dim_t DIMENSION_NO, typename TVector, typename TBox, bool IS_LOOSE_TREE = true>
    using UnigineOrthoTreeBoundingBox =
      OrthoTreeBase<BoxEntitySpanAdapter<TBox>, UnigineGeometryAdapter<DIMENSION_NO, TVector, TBox>, BoxConfiguration<IS_LOOSE_TREE>>;

    template<dim_t DIMENSION_NO, typename TVector, typename TBox, typename TContainer = std::unordered_map<index_t, TVector>>
    using UnigineOrthoTreePointMap =
      OrthoTreeBase<PointEntityMapAdapter<TVector, TContainer>, UnigineGeometryAdapter<DIMENSION_NO, TVector, TBox>, PointConfiguration<>>;

    template<dim_t DIMENSION_NO, typename TVector, typename TBox, bool IS_LOOSE_TREE = true, typename TContainer = std::unordered_map<index_t, TBox>>
    using UnigineOrthoTreeBoundingBoxMap =
      OrthoTreeBase<BoxEntityMapAdapter<TBox, TContainer>, UnigineGeometryAdapter<DIMENSION_NO, TVector, TBox>, BoxConfiguration<IS_LOOSE_TREE>>;

  } // namespace UnigineAdapter
} // namespace OrthoTree


// Tree aliases in Unigine::Math, named <tree><entity>[Map][M][D|I][s]:
// * tree: Quadtree (2D), Octree (3D, local: vec3 + Unigine::BoundBox), WorldOctree (3D, world: Vec3 + Unigine::WorldBoundBox)
// * entity: Point, Box
// * Map: entities are stored in std::unordered_map
// * M: Managed, the tree owns the entities (OrthoTree::OrthoTreeManaged)
// * D: double (dvec*), I: int (ivec*); float (vec*) otherwise
// * s: template on IS_LOOSE_TREE (true by default); the non-template alias is the loose tree
// The query helper types (BoundBox*, Ray*, Plane*, WorldRay, WorldPlane) are exported as well.
namespace Unigine
{
  namespace Math
  {
    // Helper types

    using OrthoTree::UnigineAdapter::BoundBox2d;
    using OrthoTree::UnigineAdapter::BoundBox2f;
    using OrthoTree::UnigineAdapter::BoundBox2i;
    using OrthoTree::UnigineAdapter::BoundBox3d;
    using OrthoTree::UnigineAdapter::BoundBox3f;
    using OrthoTree::UnigineAdapter::BoundBox3i;

    using OrthoTree::UnigineAdapter::Ray2d;
    using OrthoTree::UnigineAdapter::Ray2f;
    using OrthoTree::UnigineAdapter::Ray2i;
    using OrthoTree::UnigineAdapter::Ray3d;
    using OrthoTree::UnigineAdapter::Ray3f;
    using OrthoTree::UnigineAdapter::Ray3i;

    using OrthoTree::UnigineAdapter::Plane2d;
    using OrthoTree::UnigineAdapter::Plane2f;
    using OrthoTree::UnigineAdapter::Plane2i;
    using OrthoTree::UnigineAdapter::Plane3d;
    using OrthoTree::UnigineAdapter::Plane3f;
    using OrthoTree::UnigineAdapter::Plane3i;

    using OrthoTree::UnigineAdapter::WorldPlane;
    using OrthoTree::UnigineAdapter::WorldRay;

    // Core types

    // 2D: vec2, dvec2, ivec2
    using QuadtreePoint = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<2, vec2, BoundBox2f>;
    using QuadtreePointD = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<2, dvec2, BoundBox2d>;
    using QuadtreePointI = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<2, ivec2, BoundBox2i>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<2, vec2, BoundBox2f, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxDs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<2, dvec2, BoundBox2d, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxIs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<2, ivec2, BoundBox2i, IS_LOOSE_TREE>;

    using QuadtreeBox = QuadtreeBoxs<true>;
    using QuadtreeBoxD = QuadtreeBoxDs<true>;
    using QuadtreeBoxI = QuadtreeBoxIs<true>;

    // 3D: vec3 + BoundBox (local), Vec3 + WorldBoundBox (world), dvec3, ivec3
    using OctreePoint = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, vec3, Unigine::BoundBox>;
    using OctreePointD = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, dvec3, BoundBox3d>;
    using OctreePointI = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, ivec3, BoundBox3i>;
    using WorldOctreePoint = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, Vec3, Unigine::WorldBoundBox>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, vec3, Unigine::BoundBox, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxDs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, dvec3, BoundBox3d, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxIs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, ivec3, BoundBox3i, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, Vec3, Unigine::WorldBoundBox, IS_LOOSE_TREE>;

    using OctreeBox = OctreeBoxs<true>;
    using OctreeBoxD = OctreeBoxDs<true>;
    using OctreeBoxI = OctreeBoxIs<true>;
    using WorldOctreeBox = WorldOctreeBoxs<true>;

    // Managed types

    using QuadtreePointM = OrthoTree::OrthoTreeManaged<QuadtreePoint>;
    using QuadtreePointMD = OrthoTree::OrthoTreeManaged<QuadtreePointD>;
    using QuadtreePointMI = OrthoTree::OrthoTreeManaged<QuadtreePointI>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMs = OrthoTree::OrthoTreeManaged<QuadtreeBoxs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMDs = OrthoTree::OrthoTreeManaged<QuadtreeBoxDs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMIs = OrthoTree::OrthoTreeManaged<QuadtreeBoxIs<IS_LOOSE_TREE>>;

    using QuadtreeBoxM = QuadtreeBoxMs<true>;
    using QuadtreeBoxMD = QuadtreeBoxMDs<true>;
    using QuadtreeBoxMI = QuadtreeBoxMIs<true>;

    using OctreePointM = OrthoTree::OrthoTreeManaged<OctreePoint>;
    using OctreePointMD = OrthoTree::OrthoTreeManaged<OctreePointD>;
    using OctreePointMI = OrthoTree::OrthoTreeManaged<OctreePointI>;
    using WorldOctreePointM = OrthoTree::OrthoTreeManaged<WorldOctreePoint>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMs = OrthoTree::OrthoTreeManaged<OctreeBoxs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMDs = OrthoTree::OrthoTreeManaged<OctreeBoxDs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMIs = OrthoTree::OrthoTreeManaged<OctreeBoxIs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxMs = OrthoTree::OrthoTreeManaged<WorldOctreeBoxs<IS_LOOSE_TREE>>;

    using OctreeBoxM = OctreeBoxMs<true>;
    using OctreeBoxMD = OctreeBoxMDs<true>;
    using OctreeBoxMI = OctreeBoxMIs<true>;
    using WorldOctreeBoxM = WorldOctreeBoxMs<true>;

    // Map types: std::unordered_map<OrthoTree::index_t, entity>

    using QuadtreePointMap = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<2, vec2, BoundBox2f>;
    using QuadtreePointMapD = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<2, dvec2, BoundBox2d>;
    using QuadtreePointMapI = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<2, ivec2, BoundBox2i>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMaps = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<2, vec2, BoundBox2f, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapDs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<2, dvec2, BoundBox2d, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapIs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<2, ivec2, BoundBox2i, IS_LOOSE_TREE>;

    using QuadtreeBoxMap = QuadtreeBoxMaps<true>;
    using QuadtreeBoxMapD = QuadtreeBoxMapDs<true>;
    using QuadtreeBoxMapI = QuadtreeBoxMapIs<true>;

    using OctreePointMap = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<3, vec3, Unigine::BoundBox>;
    using OctreePointMapD = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<3, dvec3, BoundBox3d>;
    using OctreePointMapI = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<3, ivec3, BoundBox3i>;
    using WorldOctreePointMap = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<3, Vec3, Unigine::WorldBoundBox>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMaps = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, vec3, Unigine::BoundBox, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapDs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, dvec3, BoundBox3d, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapIs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, ivec3, BoundBox3i, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxMaps = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, Vec3, Unigine::WorldBoundBox, IS_LOOSE_TREE>;

    using OctreeBoxMap = OctreeBoxMaps<true>;
    using OctreeBoxMapD = OctreeBoxMapDs<true>;
    using OctreeBoxMapI = OctreeBoxMapIs<true>;
    using WorldOctreeBoxMap = WorldOctreeBoxMaps<true>;

    // Managed map types

    using QuadtreePointMapM = OrthoTree::OrthoTreeManaged<QuadtreePointMap>;
    using QuadtreePointMapMD = OrthoTree::OrthoTreeManaged<QuadtreePointMapD>;
    using QuadtreePointMapMI = OrthoTree::OrthoTreeManaged<QuadtreePointMapI>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapMs = OrthoTree::OrthoTreeManaged<QuadtreeBoxMaps<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapMDs = OrthoTree::OrthoTreeManaged<QuadtreeBoxMapDs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapMIs = OrthoTree::OrthoTreeManaged<QuadtreeBoxMapIs<IS_LOOSE_TREE>>;

    using QuadtreeBoxMapM = QuadtreeBoxMapMs<true>;
    using QuadtreeBoxMapMD = QuadtreeBoxMapMDs<true>;
    using QuadtreeBoxMapMI = QuadtreeBoxMapMIs<true>;

    using OctreePointMapM = OrthoTree::OrthoTreeManaged<OctreePointMap>;
    using OctreePointMapMD = OrthoTree::OrthoTreeManaged<OctreePointMapD>;
    using OctreePointMapMI = OrthoTree::OrthoTreeManaged<OctreePointMapI>;
    using WorldOctreePointMapM = OrthoTree::OrthoTreeManaged<WorldOctreePointMap>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapMs = OrthoTree::OrthoTreeManaged<OctreeBoxMaps<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapMDs = OrthoTree::OrthoTreeManaged<OctreeBoxMapDs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapMIs = OrthoTree::OrthoTreeManaged<OctreeBoxMapIs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxMapMs = OrthoTree::OrthoTreeManaged<WorldOctreeBoxMaps<IS_LOOSE_TREE>>;

    using OctreeBoxMapM = OctreeBoxMapMs<true>;
    using OctreeBoxMapMD = OctreeBoxMapMDs<true>;
    using OctreeBoxMapMI = OctreeBoxMapMIs<true>;
    using WorldOctreeBoxMapM = WorldOctreeBoxMapMs<true>;
  } // namespace Math
} // namespace Unigine

#endif
// --- End of Guarded Adapter: UNIGINE ---
