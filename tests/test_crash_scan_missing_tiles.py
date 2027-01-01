"""Crash scan 2026-12-29: 16 tiles missing, OSM not answering.
Verified already gentle: max 2 Overpass at once, server rests honoured,
backoff+jitter, stale cache fallback, OSM API fallback, manual retry
button. Holes closed: Generate stayed enabled with streets missing
(pretending complete), and fetch_features failed without saying how
much was missing / that the cache keeps what arrived."""
import pathlib, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
PREVIEW = (ROOT / "src/routegen/route_preview.cpp").read_text()
UI = (ROOT / "src/ui/route_preview_window.cpp").read_text()
OSM = (ROOT / "src/routegen/osm_data.cpp").read_text()

class MissingTiles(unittest.TestCase):
    def test_generate_blocked_when_streets_missing(self):
        self.assertIn("missing_tiles() == 0", UI)
        self.assertIn("s->missing_tiles = static_cast<int>(failed.size())", PREVIEW)
    def test_fetch_features_honest_incomplete(self):
        self.assertIn("Mancano le strade di %d gruppi tile", OSM)
        self.assertIn("La mappa NON e stata generata incompleta", OSM)
        self.assertIn("quello gia scaricato resta in cache", OSM)
    def test_gentle_retry_kept(self):
        self.assertIn("servers_rest()", PREVIEW)
        self.assertIn("Riprova strade mancanti", UI)

if __name__ == "__main__":
    unittest.main()
