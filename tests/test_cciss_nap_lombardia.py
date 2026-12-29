import pathlib, sys
ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import gtfs_sources as g

def test_cciss_registered_as_catalog_not_gtfs():
    s = next(x for x in g.SOURCES if x.id == "cciss-nap-lombardia-netex")
    assert s.kind == "catalog"
    assert s.url == "https://www.cciss.it/nap/mmtis/public/catalog/Dataset/5486"
    assert "NeTEx" in s.name and "NON e' GTFS" in s.notes
    assert "50 elementi" in s.notes and "Autoguidovie" in s.notes
    assert "nessun endpoint" in s.notes

def test_cciss_in_ui_lombardia_panel():
    ui = (ROOT / "src/ui/route_import_window.cpp").read_text()
    assert "cciss.it/nap/mmtis/public/catalog/Dataset/5486" in ui
    assert ui.count("kCcissLombardiaUrl, true") >= 5  # in-app buttons, Lombardia + zone panels
    assert "NeTEx" in ui

def test_docs_honest():
    for d in ["docs/gtfs-url-portale-29-dicembre.md", "docs/operatori-regioni-28-dicembre.md"]:
        t = (ROOT / d).read_text()
        assert "Dataset/5486" in t and "non è GTFS" in t

if __name__ == "__main__":
    test_cciss_registered_as_catalog_not_gtfs(); test_cciss_in_ui_lombardia_panel(); test_docs_honest()
    print("3/3 OK")
