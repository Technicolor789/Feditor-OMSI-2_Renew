"""Tests for tools/historical_search.py (stdlib unittest, no network)."""

import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import historical_search as hs  # noqa: E402
import timetable_extract as te  # noqa: E402
import map_plan as mp  # noqa: E402
import osm_tile_plan as otp  # noqa: E402


class TestQueries(unittest.TestCase):
    def test_viareggio_queries_like_ovi_types(self):
        q = hs.generate_queries("Viareggio", 2005)
        self.assertIn("filetype:pdf Viareggio site:cttnord.it", q)
        self.assertIn("orari Viareggio filetype:pdf site:sitabus.it", q)
        self.assertIn("orari Viareggio filetype:pdf site:piubus.it", q)
        self.assertIn("libretto orari Viareggio 2005 filetype:pdf", q)

    def test_unknown_city_still_gets_generic_queries(self):
        q = hs.generate_queries("Pioltello", 2005)
        self.assertTrue(any("Pioltello" in x and "2005" in x for x in q))
        self.assertFalse(any("site:" in x for x in q))

    def test_line_query(self):
        q = hs.generate_queries("Viareggio", 2021, line="E25")
        self.assertIn("linea E25 Viareggio orari 2021 filetype:pdf", q)


class TestWayback(unittest.TestCase):
    def test_cdx_url_filters_year_and_pdf(self):
        url = hs.wayback_cdx_url("cttnord.it", 2005, city="Viareggio")
        self.assertIn("web.archive.org/cdx/search/cdx", url)
        # Snapshot window, not snapshot year only: 2005 booklets may be
        # snapshotted in 2006 (Lazzi lesson).
        self.assertIn("from=2004", url)
        self.assertIn("to=2007", url)
        self.assertIn("application%2Fpdf", url)
        self.assertIn("Viareggio", url)

    def test_snapshot_url(self):
        self.assertEqual(
            hs.wayback_snapshot_url("20050601000000", "https://cttnord.it/x.pdf"),
            "https://web.archive.org/web/20050601000000/https://cttnord.it/x.pdf",
        )


class TestTrafficLight(unittest.TestCase):
    def test_fixture_verdicts_for_2005(self):
        fixture = Path(__file__).parent / "fixtures" / "historical_sources_synthetic.json"
        data = json.loads(fixture.read_text(encoding="utf-8"))
        verdicts = [hs.classify(hs.Source(**s), 2005) for s in data["sources"]]
        # dated 2005 = green; current 2026 asked as 2005 = red (never
        # relabel); snapshot-only = yellow; undated = red.
        self.assertEqual(verdicts, ["green", "red", "yellow", "red"])


if __name__ == "__main__":
    unittest.main()


class TestRealViareggio2005(unittest.TestCase):
    def test_lazzi_2005_sources_are_green_from_content(self):
        path = (Path(__file__).resolve().parents[1] / "docs" /
                "historical-lines-viareggio-2005.json")
        data = json.loads(path.read_text(encoding="utf-8"))
        self.assertEqual(data["year"], 2005)
        self.assertEqual(len(data["sources"]), 2)
        for s in data["sources"]:
            source = hs.Source(
                title=s["title"], url=s["url"], kind=s["kind"],
                service_from=s["service_from"], service_to=s["service_to"],
                snapshot=s["snapshot"], line_found=s["line_found"],
                evidence=s["evidence"])
            # Snapshot is 2006, but service period inside the PDF
            # covers 2005: green from content, not from snapshot date.
            self.assertTrue(s["snapshot"].startswith("2006"))
            self.assertEqual(hs.classify(source, 2005), "green")
            self.assertEqual(s["verdict"], "green")
            self.assertTrue(s["stops"])


class TestToscanaRegistry(unittest.TestCase):
    def test_toscana_cities_have_predecessor_operators(self):
        for city in hs.TOSCANA_CITIES:
            self.assertTrue(hs.operators_for(city), city)
        names = [o["name"] for o in hs.operators_for("Firenze")]
        self.assertTrue(any("ATAF" in n for n in names))
        self.assertTrue(any("Lazzi" in n for n in names))
        self.assertIn("filetype:pdf Firenze site:ataf.net",
                      hs.generate_queries("Firenze", 2005))
        self.assertTrue(hs.operators_for("  città di castello ") == [])

    def test_progress_is_plain_italian_ux(self):
        r = hs.search("Lucca", 2005)
        self.assertTrue(any("Cerco operatori di Lucca" in x for x in r["progress"]))
        self.assertTrue(any("mai inventate" in x for x in r["progress"]))


class TestTimetableExtract(unittest.TestCase):
    TEXT = ("AUTOLINEA CASOLI-CAMAIORE-VIAREGGIO in vigore dal 14/11/2005 "
            "al 30/6/2005\nLazzi\nCasoli 06:14\nCamaiore 06:50\n"
            "Viareggio D'Azeglio 07:21\n")

    def test_printed_period_anomaly_kept_and_green(self):
        r = te.extract(self.TEXT, 2005)
        self.assertEqual(r["verdict"], "green")
        self.assertEqual(r["service_from"], "20051114")
        self.assertEqual(r["service_to"], "20050630")  # as printed
        self.assertIn("not corrected", r["anomaly"])
        self.assertEqual(r["operator_printed"], "Lazzi")
        self.assertIn("Camaiore", r["stops"])

    def test_wrong_year_never_relabelled(self):
        self.assertNotEqual(te.extract(self.TEXT, 2021)["verdict"], "green")

    def test_filename_year_only_is_yellow(self):
        text = "AUTOLINEA ALFA-BETA\nAlfa 06:00\nBeta 06:30\n"
        r = te.extract(text, 2021, filename="LIBRETTO_ESTIVO_2021.pdf")
        self.assertEqual(r["verdict"], "yellow")
        self.assertEqual(r["service_from"], "")


class TestRealMapPlan(unittest.TestCase):
    def test_tiles_layers_licences(self):
        r = mp.plan(43.87, 10.25, 1500)  # Viareggio area, planning only
        self.assertEqual(r["omsi_tiles"]["total"], 100)
        names = [x["name"] for x in r["layers"]]
        self.assertEqual(names[:3], ["roads", "buildings", "stops"])
        self.assertIn("ODbL", r["licences"]["osm"])
        self.assertIn("CC BY", r["licences"]["aerial_regione_toscana"])
        self.assertIn("never baked", r["licences"]["google_bing_aerial"])
        self.assertIn("labelled exactly that", r["honest_note"])

class TestOsmTilePlan(unittest.TestCase):
    def test_classify_and_tiles(self):
        data = {"elements": [
            {"type": "way", "center": {"lat": 43.867, "lon": 10.245},
             "tags": {"highway": "tertiary", "name": "Via Roma"}},
            {"type": "way", "center": {"lat": 43.868, "lon": 10.246},
             "tags": {"building": "residential"}},
            {"type": "node", "lat": 43.8671, "lon": 10.2451,
             "tags": {"highway": "bus_stop", "name": "Piazza Mazzini"}},
            {"type": "way", "center": {"lat": 44.5, "lon": 11.0},
             "tags": {"highway": "primary"}},
        ]}
        r = otp.tile_plan(data, 43.867, 10.245, 900, "Viareggio", 2005)
        self.assertEqual(r["feature_totals"],
                         {"roads": 1, "buildings": 1, "stops": 1})
        self.assertEqual(r["omsi_tiles"]["grid"], "6x6")
        self.assertIn("ODbL", r["licence"])
        self.assertIn("today", r["honest_note"])
        self.assertIn("Piazza Mazzini", r["sample_stop_names_today"])

class TileGuardTest(unittest.TestCase):
    def test_crash_3595_blocked(self):
        from tools.map_plan import tile_guard
        g = tile_guard(3595)  # Ovi crash: Viareggio lines preview
        self.assertFalse(g["allowed_single_shot"])
        self.assertEqual(g["level"], "rosso-bloccato")
        self.assertEqual(g["phases_needed"], 36)
    def test_small_area_green(self):
        from tools.map_plan import tile_guard
        self.assertTrue(tile_guard(36)["allowed_single_shot"])

class RenewFixpackTest(unittest.TestCase):
    def test_phase_plan_resume_3595(self):
        from tools.map_plan import phase_plan
        p = phase_plan(3595, phase_done=10)
        self.assertEqual(p["resume_phase"], 11)
        self.assertEqual(len(p["phases"]), 36)
        self.assertEqual(p["phases"][10]["tiles_from"], 1001)
        self.assertIn("resume=last_saved_phase", p["log_line"])
    def test_historical_schedule_sidecar(self):
        import json
        from pathlib import Path
        from tools.historical_schedule import normalize_stop, sidecar
        data = json.loads(Path("docs/historical-lines-viareggio-2005.json").read_text(encoding="utf-8"))
        doc = sidecar(data)
        self.assertEqual(len(doc["lines"]), 2)
        self.assertEqual(sum(len(x["stops"]) for x in doc["lines"]), 32)
        self.assertEqual(normalize_stop("Viareggio p.za D'Azeglio"), "viareggio piazza d azeglio")
        self.assertIn("not republished", doc["honest_note"])
    def test_cpp_tile_guard_header_constants(self):
        from pathlib import Path
        h = Path("include/omsi/tile_guard.hpp").read_text(encoding="utf-8")
        for needle in ["kBlockTiles = 1600", "kPhaseTiles = 100", "rosso-bloccato", "checkpoint_line"]:
            self.assertIn(needle, h)
        ui = Path("src/ui/route_preview_window.cpp").read_text(encoding="utf-8")
        self.assertIn("guard.allowed_single_shot", ui)
