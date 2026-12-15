#pragma once

#include "../../adapters/cgal.h"
#include "../../serialization.h"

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
