"""Lombardia crash 2026-12-28: 259 tiles, 6051 streets, 4135 edges,
1281 crossings, 334 km; SEH 0xC0000005 read 0xFFFFFFFFFFFFFFFF in
draw_canvas (route_preview_window.cpp:908). Root cause: preview swapped
mid-frame, old streets indexed with new eff. These tests pin the guard
constants/logic in tile_guard.hpp and the swap bail-out in the preview."""
import pathlib, re, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
GUARD = (ROOT / "include/omsi/tile_guard.hpp").read_text()
PREVIEW = (ROOT / "src/ui/route_preview_window.cpp").read_text()

def const(name):
    m = re.search(rf"{name}\s*=\s*([0-9.]+)", GUARD); assert m, name; return float(m.group(1))

class TileGuardWorkload(unittest.TestCase):
    def test_lombardia_allowed_but_logged(self):
        # crash numbers must stay allowed: bug was index, not size
        self.assertLess(6051, const("kBlockStreets")); self.assertLess(4135, const("kBlockEdges"))
        self.assertLess(1281, const("kBlockCrossings")); self.assertLess(334, const("kBlockStreetKm"))
        self.assertLess(259, const("kBlockTiles"))
    def test_far_larger_blocked(self):
        self.assertGreater(25000, const("kBlockStreets")); self.assertIn("evaluate_workload", GUARD)
        self.assertIn("index_ok", GUARD); self.assertIn("streets=", GUARD)
    def test_preview_swap_bailout(self):
        self.assertIn("pv_hold", PREVIEW); self.assertIn("s.pv != pv_hold", PREVIEW)
        self.assertIn("preview swapped mid-frame", PREVIEW)
        self.assertIn("index_ok(i, s.pv->streets.size(), s.eff.size())", PREVIEW)
        self.assertIn("eff_ok(h.street, h.seg)", PREVIEW)
        self.assertNotIn("for (std::size_t i = 0; i < p.streets.size(); ++i) {\n            const auto& st = p.streets[i];\n            if (!in_view(st))", PREVIEW)
if __name__ == "__main__": unittest.main()
