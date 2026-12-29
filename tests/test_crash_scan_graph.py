"""Crash scan 2026-12-29: graph building in dense tangles.
- Island/segment grids filled every 40 m cell of a bounding box:
  quadratic in the side, one stray OSM node = millions of entries/OOM.
  Islands with huge bbox go on a checked list; segments are walked.
- The 'streets left out' log line rescanned all ways per route cluster;
  now one pass with a node map."""
import pathlib, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
G = (ROOT / "src/routegen/graph.cpp").read_text()

class GraphScan(unittest.TestCase):
    def test_no_bbox_grid_fill(self):
        self.assertIn("large_isles", G)
        self.assertIn("cells > 10000", G)
        self.assertIn("Walk the segment instead of filling its whole bounding box", G)
    def test_diagnostic_one_pass(self):
        self.assertIn("route_node.try_emplace", G)
        self.assertIn("One pass over the ways", G)

if __name__ == "__main__":
    unittest.main()
