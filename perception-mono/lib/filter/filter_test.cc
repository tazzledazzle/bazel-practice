#include "lib/filter/filter.h"

#include "gtest/gtest.h"

namespace filter {
namespace {

TEST(RangeFilterTest, KeepsOnlyPointsInRange) {
  std::vector<Point3> pts = {{0.5, 0, 0}, {3, 4, 0}, {30, 0, 0}};
  auto out = RangeFilter(pts, 1.0, 10.0);
  ASSERT_EQ(out.size(), 1u);
  EXPECT_EQ(out[0], (Point3{3, 4, 0}));
}

TEST(RemoveGroundTest, DropsPointsAtOrBelowThreshold) {
  std::vector<Point3> pts = {{0, 0, -0.1}, {0, 0, 0.0}, {0, 0, 0.5}};
  auto out = RemoveGround(pts, 0.0);
  ASSERT_EQ(out.size(), 1u);
  EXPECT_DOUBLE_EQ(out[0].z, 0.5);
}

TEST(VoxelDownsampleTest, CollapsesPointsInSameVoxel) {
  std::vector<Point3> pts = {{0.1, 0.1, 0.1}, {0.2, 0.2, 0.2}, {1.5, 0, 0}};
  auto out = VoxelDownsample(pts, 1.0);
  ASSERT_EQ(out.size(), 2u);
  EXPECT_EQ(out[0], pts[0]);  // first seen wins
  EXPECT_EQ(out[1], pts[2]);
}

TEST(VoxelDownsampleTest, NonPositiveVoxelIsIdentity) {
  std::vector<Point3> pts = {{0, 0, 0}, {0, 0, 0}};
  EXPECT_EQ(VoxelDownsample(pts, 0).size(), 2u);
}

TEST(VoxelDownsampleTest, NegativeCoordinatesFloorCorrectly) {
  // -0.1 and 0.1 are in different voxels (floor), unlike truncation.
  std::vector<Point3> pts = {{-0.1, 0, 0}, {0.1, 0, 0}};
  EXPECT_EQ(VoxelDownsample(pts, 1.0).size(), 2u);
}

}  // namespace
}  // namespace filter
