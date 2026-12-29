"""Crash scan 2026-12-29: anti-crash guard kept, never weakened.
Two holes closed: (1) Generate could pass the workload guard on a
half-downloaded preview (streets still 0 while busy); (2) a NaN
street_km slipped past every '>' comparison. Thresholds unchanged."""
import pathlib, re, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
GUARD = (ROOT / "include/omsi/tile_guard.hpp").read_text()
PREVIEW = (ROOT / "src/ui/route_preview_window.cpp").read_text()

class GuardIntegrity(unittest.TestCase):
    def test_thresholds_unchanged(self):
        for name, val in [("kBlockTiles","1600"),("kBlockStreets","20000"),
                          ("kBlockEdges","15000"),("kBlockCrossings","5000")]:
            self.assertRegex(GUARD, rf"{name}\s*=\s*{val}\b")
        self.assertIn("kBlockStreetKm = 1000.0", GUARD)
    def test_nan_km_blocked(self):
        self.assertIn("!std::isfinite(w.street_km)", GUARD)
    def test_generate_needs_settled_preview(self):
        self.assertIn("bool preview_settled()", PREVIEW)
        self.assertIn("!rg::preview_job().busy()", PREVIEW)
        self.assertIn("s.pv->edits_no >= s.last_no", PREVIEW)
        self.assertIn("const bool can = preview_settled()", PREVIEW)
        self.assertIn("if (!preview_settled() || !guard.allowed_single_shot)", PREVIEW)

if __name__ == "__main__":
    unittest.main()
