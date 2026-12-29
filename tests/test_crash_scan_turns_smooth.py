"""Crash scan 2026-12-29: tangled crossings.
- allowed_turns: the 400 cap bounded expansions, not the queue; a mega
  cluster queued states without limit (each with two heap vectors), and
  every expansion scanned all inner streets. Now inner streets are
  indexed by node and the queue is capped.
- restriction relations: from x to cross product capped.
- smooth thin(): Douglas-Peucker recursion depth was the point count on
  a zigzag; now an explicit stack, same output."""
import pathlib, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
TURNS = (ROOT / "src/routegen/turns.cpp").read_text()
SMOOTH = (ROOT / "src/routegen/smooth.cpp").read_text()

class TurnsSmooth(unittest.TestCase):
    def test_queue_capped_and_indexed(self):
        self.assertIn("inner_at", TURNS)
        self.assertIn("if (q.size() >= 4000) break;", TURNS)
        self.assertIn("for (const int ii : touching->second)", TURNS)
    def test_restriction_cross_product_capped(self):
        self.assertIn("from.size() > 64 || to.size() > 64", TURNS)
    def test_thin_iterative(self):
        self.assertIn("explicit stack", SMOOTH)
        self.assertNotIn("thin(p, a, k, tol, out)", SMOOTH)

if __name__ == "__main__":
    unittest.main()
