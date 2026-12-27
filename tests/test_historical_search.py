"""Tests for tools/historical_search.py (stdlib unittest, no network)."""

import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import historical_search as hs  # noqa: E402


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
        url = hs.wayback_cdx_url("cttnord.it", 2005)
        self.assertIn("web.archive.org/cdx/search/cdx", url)
        self.assertIn("from=2005", url)
        self.assertIn("to=2005", url)
        self.assertIn("application%2Fpdf", url)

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
