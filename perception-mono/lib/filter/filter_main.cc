// filter_main: read a text-format perception.Frame, apply the filter chain,
// and print the filtered Frame in text format.
//
// Usage: filter_main <frame.textproto> [max_range=50] [voxel=0.2] [ground_z=0.1]

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

#include "google/protobuf/text_format.h"
#include "lib/filter/filter.h"
#include "proto/frame.pb.h"

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "usage: " << argv[0]
              << " <frame.textproto> [max_range] [voxel] [ground_z]\n";
    return 2;
  }
  const double max_range = argc > 2 ? std::atof(argv[2]) : 50.0;
  const double voxel = argc > 3 ? std::atof(argv[3]) : 0.2;
  const double ground_z = argc > 4 ? std::atof(argv[4]) : 0.1;

  std::ifstream in(argv[1]);
  if (!in) {
    std::cerr << "cannot open " << argv[1] << "\n";
    return 1;
  }
  std::stringstream buf;
  buf << in.rdbuf();

  perception::Frame frame;
  if (!google::protobuf::TextFormat::ParseFromString(buf.str(), &frame)) {
    std::cerr << "failed to parse " << argv[1] << "\n";
    return 1;
  }

  std::vector<geometry::Point3> pts;
  for (const auto& p : frame.points()) pts.push_back({p.x(), p.y(), p.z()});

  pts = filter::RangeFilter(pts, 0.0, max_range);
  pts = filter::RemoveGround(pts, ground_z);
  pts = filter::VoxelDownsample(pts, voxel);

  perception::Frame out;
  out.set_frame_id(frame.frame_id());
  out.set_timestamp_ns(frame.timestamp_ns());
  for (const auto& p : pts) {
    auto* o = out.add_points();
    o->set_x(p.x);
    o->set_y(p.y);
    o->set_z(p.z);
  }
  std::string text;
  google::protobuf::TextFormat::PrintToString(out, &text);
  std::cout << text;
  std::cerr << "kept " << out.points_size() << " of " << frame.points_size()
            << " points\n";
  return 0;
}
