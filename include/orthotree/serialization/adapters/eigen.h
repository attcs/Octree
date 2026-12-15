#pragma once

#include "../../adapters/eigen.h"
#include "../../serialization.h"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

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
        if (expectedSize > static_cast<std::uint64_t>((std::numeric_limits<Eigen::Index>::max)()) ||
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
          ar& item;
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
