#ifndef PERCEPTION_MONO_LIB_GEOMETRY_GEOMETRY_H_
#define PERCEPTION_MONO_LIB_GEOMETRY_GEOMETRY_H_

#include <optional>
#include <span>

namespace geometry {

struct Point3 {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;

  bool operator==(const Point3&) const = default;
};

// Axis-aligned bounding box.
struct Aabb {
  Point3 min;
  Point3 max;

  Point3 Center() const;
  Point3 Extent() const;  // full size along each axis
  bool Contains(const Point3& p) const;
};

double Distance(const Point3& a, const Point3& b);
// Horizontal (ground-plane) distance, ignoring z.
double Distance2D(const Point3& a, const Point3& b);

// Smallest AABB containing all points; nullopt for an empty span.
std::optional<Aabb> ComputeAabb(std::span<const Point3> points);

}  // namespace geometry

#endif  // PERCEPTION_MONO_LIB_GEOMETRY_GEOMETRY_H_
