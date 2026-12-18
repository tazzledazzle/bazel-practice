import os
import unittest

from tools.replay import replay
from proto import frame_pb2


class FrameStatsTest(unittest.TestCase):
    def test_empty_frame(self):
        self.assertEqual(replay.frame_stats(frame_pb2.Frame(frame_id="e")), {"frame_id": "e", "points": 0})

    def test_ranges(self):
        f = frame_pb2.Frame(frame_id="f")
        f.points.add(x=3, y=4, z=0)
        f.points.add(x=0, y=0, z=2)
        s = replay.frame_stats(f)
        self.assertEqual(s["points"], 2)
        self.assertAlmostEqual(s["min_range"], 2.0)
        self.assertAlmostEqual(s["max_range"], 5.0)
        self.assertAlmostEqual(s["mean_z"], 1.0)

    def test_load_sample_frame(self):
        # Exercises `data` deps: the file must be declared in BUILD to be visible in the sandbox.
        path = os.path.join(os.environ["TEST_SRCDIR"], os.environ["TEST_WORKSPACE"], "data/sample_frame.textproto")
        self.assertEqual(replay.load_frame(path).frame_id, "sample-001")


if __name__ == "__main__":
    unittest.main()
