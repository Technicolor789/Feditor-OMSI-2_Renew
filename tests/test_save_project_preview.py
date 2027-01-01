import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
UI = (ROOT / "src/ui/route_preview_window.cpp").read_text(encoding="utf-8")
UPDATER = (ROOT / "src/app/updater.cpp").read_text(encoding="utf-8")


class SaveProjectPreview(unittest.TestCase):
    def test_buttons_and_atomic_versioned_manifest(self):
        for needle in [
            'ImGui::Button("Salva progetto"',
            'ImGui::Button("Apri progetto salvato"',
            'draw_project_box();',
            'feditor-renew-project',
            'version\\":1',
            '".feditor" / "projects"',
            '"project.json"',
            'project_atomic_write',
            '".tmp"',
            '".bak"',
        ]:
            self.assertIn(needle, UI)

    def test_manifest_state_without_heavy_duplication(self):
        for needle in [
            'saved_at\\":',
            'historical_year\\":',
            'historical_city\\":',
            'route_tiles\\":',
            'map_tiles\\":',
            'loaded_tiles\\":',
            'streets\\":',
            'street_km\\":',
            'crossings\\":',
            'missing_tiles\\":',
            'cache_dir\\":',
            'checkpoint\\":',
            'settings\\":',
            'edits\\":',
            'lines\\":',
            "rg::write_edits(edits, s.edits)",
            "tile e strade restano in cache, niente mappa generata",
        ]:
            self.assertIn(needle, UI)

    def test_reopen_reuses_preview_and_cache(self):
        for needle in [
            "open_saved_project()",
            "rg::read_edits(text, edits)",
            "open_route_preview(o, start)",
            "cache riusata",
            "Progetto salvato non leggibile o versione non supportata",
            "Nessun progetto salvato trovato",
        ]:
            self.assertIn(needle, UI)

    def test_save_only_when_tiles_or_streets_exist(self):
        self.assertIn("const bool can_save = s.pv", UI)
        self.assertIn("rg::preview_job().missing_tiles() > 0", UI)

    def test_updater_still_off_by_default(self):
        self.assertIn("FEDITOR_RENEW_UPDATE_CHECK", UPDATER)
        self.assertIn("FEDITOR_RENEW_COUNT", UPDATER)


if __name__ == "__main__":
    unittest.main()
