#include "lib/filter/filter.h"

#include <cmath>
#include <cstdint>
#include <set>
#include <tuple>

namespace filter {

std::vector<Point3> RangeFilter(const std::vector<Point3>& points,
                                double min_range, double max_range) {
  std::vector<Point3> out;
  const Point3 origin;
  for (const Point3& p : points) {
    const double d = geometry::Distance(origin, p);
    if (d >= min_range && d <= max_range) out.push_back(p);
  }
  return out;
}

std::vector<Point3> RemoveGround(const std::vector<Point3>& points,
                                 double ground_z) {
  std::vector<Point3> out;
  for (const Point3& p : points) {
    if (p.z > ground_z) out.push_back(p);
  }
  return out;
}

std::vector<Point3> VoxelDownsample(const std::vector<Point3>& points,
                                    double voxel_size) {
  if (voxel_size <= 0) return points;
  std::set<std::tuple<int64_t, int64_t, int64_t>> seen;
  std::vector<Point3> out;
  for (const Point3& p : points) {
    auto key = std::make_tuple(static_cast<int64_t>(std::floor(p.x / voxel_size)),
                               static_cast<int64_t>(std::floor(p.y / voxel_size)),
                               static_cast<int64_t>(std::floor(p.z / voxel_size)));
    if (seen.insert(key).second) out.push_back(p);
  }
  return out;
}

}  // namespace filter
