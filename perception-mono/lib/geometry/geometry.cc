#include "lib/geometry/geometry.h"

#include <algorithm>
#include <cmath>

namespace geometry {

Point3 Aabb::Center() const {
  return {(min.x + max.x) / 2, (min.y + max.y) / 2, (min.z + max.z) / 2};
}

Point3 Aabb::Extent() const {
  return {max.x - min.x, max.y - min.y, max.z - min.z};
}

bool Aabb::Contains(const Point3& p) const {
  return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y &&
         p.z >= min.z && p.z <= max.z;
}

double Distance(const Point3& a, const Point3& b) {
  return std::sqrt(std::pow(a.x - b.x, 2) + std::pow(a.y - b.y, 2) +
                   std::pow(a.z - b.z, 2));
}

double Distance2D(const Point3& a, const Point3& b) {
  return std::hypot(a.x - b.x, a.y - b.y);
}

std::optional<Aabb> ComputeAabb(std::span<const Point3> points) {
  if (points.empty()) return std::nullopt;
  Aabb box{points.front(), points.front()};
  for (const Point3& p : points) {
    box.min = {std::min(box.min.x, p.x), std::min(box.min.y, p.y),
               std::min(box.min.z, p.z)};
    box.max = {std::max(box.max.x, p.x), std::max(box.max.y, p.y),
               std::max(box.max.z, p.z)};
  }
  return box;
}

}  // namespace geometry
