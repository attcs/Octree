#pragma once

#include "../../adapters/glm.h"
#include "../../serialization.h"
#include <stdexcept>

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
