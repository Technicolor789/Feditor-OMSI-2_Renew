"""Crash scan 2026-12-29: generation with many intersections.
- Mouth optimisation retained a 260x260 photo + copied sub-network per
  crossing: GBs at thousands of crossings. Capped, crossings still built.
- read_hops fed each member street's hop copies into the next member:
  multiplicative hop growth. Variants from the original hops only.
- cell() cast NaN/inf coordinates to int (UB); now clamped.
- close-photo cache bounded by bytes in practice (2048 px, fewer kept)."""
import pathlib, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
MOUTHS = (ROOT / "src/routegen/route_map_gen_mouths.inc.cpp").read_text()
BUILD = (ROOT / "src/routegen/route_map_gen_build.inc.cpp").read_text()
GEN = (ROOT / "src/routegen/route_map_gen.cpp").read_text()

class GenerationScan(unittest.TestCase):
    def test_mouth_cap(self):
        self.assertIn("net.clusters.size() > 4000", MOUTHS)
        self.assertIn("optimisation skipped to protect memory", MOUTHS)
    def test_hops_original_only(self):
        self.assertIn("const std::size_t hops0 = m.hops.size();", BUILD)
        self.assertIn("for (std::size_t i = 0; i < hops0; ++i)", BUILD)
    def test_cell_sanitized_and_photo_budget(self):
        self.assertIn("268435456.0", GEN)
        self.assertIn("half_image(load_image(photo_file(k)), 2048)", GEN)

if __name__ == "__main__":
    unittest.main()
