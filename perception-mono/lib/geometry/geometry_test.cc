#include "lib/geometry/geometry.h"

#include <vector>

#include "gtest/gtest.h"

namespace geometry {
namespace {

TEST(DistanceTest, ThreeFourFive) {
  EXPECT_DOUBLE_EQ(Distance({0, 0, 0}, {3, 4, 0}), 5.0);
}

TEST(DistanceTest, TwoDIgnoresZ) {
  EXPECT_DOUBLE_EQ(Distance2D({0, 0, 0}, {3, 4, 100}), 5.0);
}

TEST(AabbTest, EmptyInputHasNoBox) {
  EXPECT_FALSE(ComputeAabb({}).has_value());
}

TEST(AabbTest, ComputesBounds) {
  std::vector<Point3> pts = {{1, 2, 3}, {-1, 5, 0}, {4, -2, 1}};
  auto box = ComputeAabb(pts);
  ASSERT_TRUE(box.has_value());
  EXPECT_EQ(box->min, (Point3{-1, -2, 0}));
  EXPECT_EQ(box->max, (Point3{4, 5, 3}));
  EXPECT_EQ(box->Extent(), (Point3{5, 7, 3}));
  EXPECT_EQ(box->Center(), (Point3{1.5, 1.5, 1.5}));
}

TEST(AabbTest, ContainsIsInclusive) {
  Aabb box{{0, 0, 0}, {1, 1, 1}};
  EXPECT_TRUE(box.Contains({1, 1, 1}));
  EXPECT_FALSE(box.Contains({1.01, 0, 0}));
}

}  // namespace
}  // namespace geometry
