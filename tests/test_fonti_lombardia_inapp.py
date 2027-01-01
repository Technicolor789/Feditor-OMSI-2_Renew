import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
UI = (ROOT / "src/ui/route_import_window.cpp").read_text()
OSM = (ROOT / "src/routegen/osm_data.cpp").read_text()
SRC = (ROOT / "tools/gtfs_sources.py").read_text()

ASSETS = {
    "kCcissStarAssetUrl": "https://www.cciss.it/nap/mmtis/public/catalog/Asset/132349",
    "kCcissAgiAssetUrl": "https://www.cciss.it/nap/mmtis/public/catalog/Asset/686247",
    "kCcissAtmAssetUrl": "https://www.cciss.it/nap/mmtis/public/catalog/Asset/191301",
    "kCcissAddaBusAssetUrl": "https://www.cciss.it/nap/mmtis/public/catalog/Asset/2000147",
    "kCcissNetAssetUrl": "https://www.cciss.it/nap/mmtis/public/catalog/Asset/131272",
    "kCcissAtbAssetUrl": "https://www.cciss.it/nap/mmtis/public/catalog/Asset/131309",
    "kCcissSaiTreviglioAssetUrl": "https://www.cciss.it/nap/mmtis/public/catalog/Asset/310444",
    "kCcissStieAssetUrl": "https://www.cciss.it/nap/mmtis/public/catalog/Asset/132021",
}

def test_cciss_asset_buttons_read_inside_not_browser():
    # Ovi 2026-12-29: direct NeTEx asset pages STAR/AGI/ATM, verified level-1 gz:xml
    for const, url in ASSETS.items():
        assert f'{const} = "{url}"' in UI
        assert f"{const}, true" in UI  # in_app flag, Lombardia panel and/or zone panel
    assert 'open_source_url("https://www.cciss.it' not in UI
    assert "Asset 132349" in UI and "Asset 686247" in UI and "Asset 191301" in UI and "Asset 2000147" in UI and "Asset 131272" in UI and "Asset 131309" in UI and "Asset 310444" in UI and "Asset 132021" in UI
    # AddaBus zone panel too, not only Lombardia panel
    assert '"AddaBus", {{"AddaBus CCISS NeTEx Asset 2000147", kCcissAddaBusAssetUrl, true}' in UI
    # NET zone panel too, not only Lombardia panel
    assert '"NET", {{"NET Trasporti CCISS NeTEx Asset 131272", kCcissNetAssetUrl, true}' in UI
    assert '"ATB Bergamo", {{"ATB Bergamo CCISS NeTEx Asset 131309", kCcissAtbAssetUrl, true}' in UI
    assert '"SAI Treviglio", {{"SAI Treviglio CCISS NeTEx Asset 310444 (Cassano d\'Adda)", kCcissSaiTreviglioAssetUrl, true}' in UI
    assert '"STIE", {{"STIE CCISS NeTEx Asset 132021", kCcissStieAssetUrl, true}' in UI

def test_atm_milano_gtfs_buttons_read_inside():
    # Comune ds929 + AMAT both give the same direct gtfs.zip (verified 2026-12-29)
    assert 'kAtmGtfsZipUrl = "https://dati.comune.milano.it/gtfs.zip"' in UI
    assert "ds929-orari-del-trasporto-pubblico-locale" in UI
    assert "amat-mi.it/it/servizi/pubblicazione-orari-trasporto-pubblico-locale-formato-gtfs" in UI
    for const in ("kAtmGtfsZipUrl", "kAtmGtfsDatasetUrl", "kAmatGtfsUrl"):
        assert f"{const}, true" in UI
    assert 'open_source_url("https://dati.comune.milano.it' not in UI
    assert 'open_source_url("https://www.amat-mi.it' not in UI

def test_agenzia_tpl_catalogue_inapp_usbshare_marked_ko():
    assert 'kAgenziaTplGtfsUrl = "https://agenziatpl.it/open-data/gtfs"' in UI
    assert "kAgenziaTplGtfsUrl, true" in UI  # catalogue read inside, niente browser
    assert "usbshare KO" in UI and "[usbshare KO]" in UI
    # scanner: usbshare host classified, low score, labelled with the fallback
    assert 'url_host(url) == "usbshare.agenziatpl.it") return "usbshare_ko"' in OSM
    assert 'r.kind == "usbshare_ko" ? 10' in OSM
    assert "usbshare KO: usa fallback CCISS NeTEx o GTFS ATM Comune/AMAT" in OSM
    # clicking a usbshare link explains and downloads nothing
    assert 'resource_kind(url, "") == "usbshare_ko"' in OSM
    assert "Portale usbshare Agenzia TPL KO/non disponibile (verificato 29/12/2026)" in OSM
    assert "Asset 132349" in OSM and "Asset 686247" in OSM and "Asset 191301" in OSM

def test_preview_poll_not_recursive():
    # regression: poll_gtfs_preview used to call itself forever
    body = UI.split("void poll_gtfs_preview() {", 1)[1].split("}", 1)[0]
    assert "poll_gtfs_preview();" not in body
    assert "ready(s.gtfs_url_job)" in UI

def test_sources_registry_aligned():
    for sid in ("atm-milano-gtfs", "cciss-star-netex", "cciss-autoguidovie-netex", "cciss-atm-netex", "cciss-addabus-netex", "cciss-net-netex", "cciss-atb-netex", "cciss-sai-treviglio-netex", "cciss-stie-netex"):
        assert f'"{sid}"' in SRC
    assert "usbshare.agenziatpl.it: KO/non disponibile verificato 2026-12-29" in SRC
    assert "https://dati.comune.milano.it/gtfs.zip" in SRC

if __name__ == "__main__":
    test_cciss_asset_buttons_read_inside_not_browser()
    test_atm_milano_gtfs_buttons_read_inside()
    test_agenzia_tpl_catalogue_inapp_usbshare_marked_ko()
    test_preview_poll_not_recursive()
    test_sources_registry_aligned()
    print("5/5 OK")
