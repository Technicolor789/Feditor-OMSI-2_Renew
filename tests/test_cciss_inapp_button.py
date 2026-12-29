import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
UI = (ROOT / "src/ui/route_import_window.cpp").read_text()
OSM = (ROOT / "src/routegen/osm_data.cpp").read_text()

def test_cciss_button_reads_inside_feditor_not_browser():
    # Ovi 2026-12-29: clicked CCISS NeTEx button, browser opened. Fix:
    assert "kCcissLombardiaUrl, true" in UI  # in_app flag on the Dataset 5486 button
    assert UI.count("start_gtfs_url_preview(src.url)") >= 2  # Lombardia panel + zone panel
    assert "leggi dentro Feditor" in UI and "Niente browser" in UI
    # CCISS url never handed to the browser opener
    assert 'open_source_url("https://www.cciss.it' not in UI
    assert "if (src.in_app) start_gtfs_url_preview(src.url)" in UI and "else open_source_url(src.url)" in UI

def test_cciss_preview_and_import_in_app():
    assert "draw_gtfs_preview(&next, \"cciss_lombardia_preview\")" in UI
    assert "draw_gtfs_preview(nullptr, \"cciss_zone_preview\")" in UI
    assert "Importa queste linee in Feditor (OK mio)" in UI
    assert "cciss_preview_active()" in UI

def test_scanner_classifies_cciss_download_links_as_netex():
    assert "download/blob/asset/" in OSM
    assert 'path.ends_with("/checkedresource")' in OSM
    assert 'return "netex"' in OSM
    # catalogue download-button attributes are scanned too
    for attr in ['"data-href"', '"data-url"', '"formaction"']:
        assert attr in OSM
    assert "(Asset " in OSM  # 50 operators distinguished in the resource list

if __name__ == "__main__":
    test_cciss_button_reads_inside_feditor_not_browser()
    test_cciss_preview_and_import_in_app()
    test_scanner_classifies_cciss_download_links_as_netex()
    print("3/3 OK")
