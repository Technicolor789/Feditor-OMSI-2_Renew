"""Crash scan 2026-12-29: 'fasi da 100 tile' created no phases.
Root cause: phases were only arithmetic in the guard message plus a log
line - no checkpoint file, no resume point, and the blocked message
promised phases as if they unlocked the block. Now a real atomic
checkpoint (.feditor-checkpoint.json) is written every 100 tiles, the
stage names the phase, an interrupted folder says so, and the guard
message is honest. Anti-crash limits unchanged."""
import pathlib, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
BUILD = (ROOT / "src/routegen/route_map_gen_build.inc.cpp").read_text()
GUARD = (ROOT / "include/omsi/tile_guard.hpp").read_text()

class Phases(unittest.TestCase):
    def test_real_checkpoint(self):
        self.assertIn(".feditor-checkpoint.json", BUILD)
        self.assertIn("write_checkpoint(n,", BUILD)
        self.assertIn("n % 100 == 0", BUILD)
    def test_interrupted_folder_says_resume(self):
        self.assertIn("generación a fases interrumpida", BUILD)
    def test_guard_honest_and_limits_kept(self):
        self.assertIn("non sbloccano questo blocco", GUARD)
        self.assertIn("kBlockTiles = 1600", GUARD)

if __name__ == "__main__":
    unittest.main()
