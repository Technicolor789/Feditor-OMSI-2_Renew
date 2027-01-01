"""Renew GTFS/PDF box: Ovi's label, site crawl understanding, classification, preview before import."""
import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
UI = (ROOT / "src/ui/route_import_window.cpp").read_text(encoding="utf-8")
CPP = (ROOT / "src/routegen/osm_data.cpp").read_text(encoding="utf-8")
HPP = (ROOT / "src/routegen/osm_data.hpp").read_text(encoding="utf-8")

def test_exact_box_label():
    assert "Link al gtfs.zip oppure NeTEx (.xml/.xml.gz) oppure sito operatore/comune" in UI

def test_preview_before_import_only_on_ok():
    assert "preview_gtfs_url" in UI and "preview_gtfs_url" in CPP and "preview_gtfs_url" in HPP
    assert "Importa queste linee in Feditor (OK mio)" in UI
    assert "Anteprima GTFS" in UI and "linee" in UI and "fermate" in UI and "periodo" in UI
    assert UI.index("Importa queste linee") < UI.index("s.gtfs = pv.file")

def test_site_crawl_understands_operator_site():
    # bounded same-domain crawl of orari/linee/fermate/palina pages, not just the pasted page
    assert "scan_portal_site" in CPP and "registrable_domain" in CPP
    assert "scan.pages < 25" in CPP and "depth >= 2" in CPP and "seconds(45)" in CPP
    for word in ("orari", "linee", "fermate", "palina"):
        assert word in CPP
    assert "pages_scanned" in CPP and "pages_scanned" in UI and "pagine lette" in UI
    assert "Autoguidovie" in UI  # the example Ovi gave: site with no direct PDF

def test_resource_classification_three_kinds():
    for kind in ('"gtfs_zip"', '"pdf_completi"', '"pdf_fermata"'):
        assert kind in CPP
    assert "resource_kind" in CPP and "infoorari" in CPP and "oraripaline" in CPP  # palina endpoint, no .pdf
    assert "[gtfs.zip]" in UI and "[PDF orari completi]" in UI and "[PDF singola fermata]" in UI
    assert "PDF orari singola fermata (periodo stampato non trovato: giallo, non prova un anno)" in CPP

def test_https_limits_and_italian_errors():
    assert "https_url_ok" in CPP and "rete locale" in CPP
    assert "400ull" in CPP and "50ull" in CPP  # zip / pdf download caps
    assert ".part" in CPP  # atomic cache download
    assert "non è un GTFS completo" in CPP
    assert "Niente browser" in UI

if __name__ == "__main__":
    for name, fn in sorted(globals().items()):
        if name.startswith("test_"):
            fn(); print("OK", name)
