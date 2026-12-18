#ifndef PERCEPTION_MONO_LIB_FILTER_FILTER_H_
#define PERCEPTION_MONO_LIB_FILTER_FILTER_H_

#include <vector>

#include "lib/geometry/geometry.h"

namespace filter {

using geometry::Point3;

// Keep points whose 3D distance from the origin is in [min_range, max_range].
std::vector<Point3> RangeFilter(const std::vector<Point3>& points,
                                double min_range, double max_range);

// Drop points at or below `ground_z` (naive flat-ground removal).
std::vector<Point3> RemoveGround(const std::vector<Point3>& points,
                                 double ground_z);

// Keep one representative (the first seen) point per voxel of edge `voxel_size`.
// Output order follows first appearance, so results are deterministic.
std::vector<Point3> VoxelDownsample(const std::vector<Point3>& points,
                                    double voxel_size);

}  // namespace filter

#endif  // PERCEPTION_MONO_LIB_FILTER_FILTER_H_
