"""Renew GTFS URL box: exact label, in-app portal scan, preview before import, no browser result."""
import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
UI = (ROOT / "src/ui/route_import_window.cpp").read_text(encoding="utf-8")
CPP = (ROOT / "src/routegen/osm_data.cpp").read_text(encoding="utf-8")
HPP = (ROOT / "src/routegen/osm_data.hpp").read_text(encoding="utf-8")

def test_exact_box_label():
    assert "Inserire URL dello .zip GTFS oppure portale orari dei PDF completi" in UI

def test_preview_before_import_only_on_ok():
    assert "preview_gtfs_url" in UI and "preview_gtfs_url" in CPP and "preview_gtfs_url" in HPP
    assert "Importa queste linee in Feditor (OK mio)" in UI
    assert "Anteprima GTFS" in UI and "linee" in UI and "fermate" in UI and "periodo" in UI
    # import sets the own-GTFS source only from the preview button handler
    assert UI.index("Importa queste linee") < UI.index("s.gtfs = pv.file")

def test_portal_scan_zip_and_pdf():
    assert "portal_resources" in CPP
    assert '"gtfs_zip"' in CPP and '"pdf_orari"' in CPP
    assert "Trovati nel portale" in UI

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
