"""replay: load text-format Frames, print stats, optionally call the Detector.

Examples:
  bazel run //tools/replay -- data/sample_frame.textproto
  bazel run //services/detector &            # in another shell
  bazel run //tools/replay -- --server localhost:50051 data/sample_frame.textproto
"""

import argparse
import math
import sys

import grpc
from google.protobuf import text_format

from proto import detection_pb2, frame_pb2

# Full method name from `service Detector { rpc Detect }` in package `perception`.
_DETECT_METHOD = "/perception.Detector/Detect"


def load_frame(path: str) -> frame_pb2.Frame:
    with open(path, encoding="utf-8") as f:
        return text_format.Parse(f.read(), frame_pb2.Frame())


def frame_stats(frame: frame_pb2.Frame) -> dict:
    """Pure function (easy to unit test): summary stats for a frame."""
    if not frame.points:
        return {"frame_id": frame.frame_id, "points": 0}
    ranges = [math.sqrt(p.x**2 + p.y**2 + p.z**2) for p in frame.points]
    return {
        "frame_id": frame.frame_id,
        "points": len(frame.points),
        "min_range": min(ranges),
        "max_range": max(ranges),
        "mean_z": sum(p.z for p in frame.points) / len(frame.points),
    }


def detect(frame: frame_pb2.Frame, server: str, timeout_s: float) -> detection_pb2.DetectionList:
    # Generic stub: avoids needing grpcio-tools / generated *_pb2_grpc at all.
    with grpc.insecure_channel(server) as channel:
        call = channel.unary_unary(
            _DETECT_METHOD,
            request_serializer=frame_pb2.Frame.SerializeToString,
            response_deserializer=detection_pb2.DetectionList.FromString,
        )
        return call(frame, timeout=timeout_s)


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("frames", nargs="+", help="text-format Frame files")
    parser.add_argument("--server", help="host:port of a Detector gRPC service")
    parser.add_argument("--timeout", type=float, default=5.0)
    args = parser.parse_args(argv)

    for path in args.frames:
        frame = load_frame(path)
        print(f"{path}: {frame_stats(frame)}")
        if args.server:
            try:
                result = detect(frame, args.server, args.timeout)
            except grpc.RpcError as e:
                print(f"  detect failed: {e.code().name}: {e.details()}", file=sys.stderr)
                return 1
            for d in result.detections:
                print(
                    f"  #{d.id} center=({d.center.x:.2f},{d.center.y:.2f},{d.center.z:.2f}) "
                    f"extent=({d.extent.x:.2f},{d.extent.y:.2f},{d.extent.z:.2f}) n={d.point_count}"
                )
    return 0


if __name__ == "__main__":
    sys.exit(main())
