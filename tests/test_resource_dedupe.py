import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
OSM = (ROOT / "src/routegen/osm_data.cpp").read_text()
UI = (ROOT / "src/ui/route_import_window.cpp").read_text()

def test_dedupe_by_cciss_asset_id_not_exact_url():
    # Ovi screenshot 2026-12-29: same NeTEx Asset listed twice
    # (checkedResource + resource spellings, repeated on crawled pages)
    assert "resource_dedupe_key" in OSM
    assert 'return kind + ":cciss-asset:" + id' in OSM
    assert "seen_resources.find(key)" in OSM
    assert "seen_resources.insert(link.url)" not in OSM
    # validated spelling kept, still one row
    assert "/checkedresource" in OSM and "one row only" in OSM

def test_operator_labels_for_known_assets():
    for asset, op in [("132349","STAR Mobility"),("686247","Autoguidovie"),("191301","ATM Milano"),
                      ("2000147","AddaBus"),("131272","NET Trasporti"),("132312","Brescia Trasporti"),("131309","ATB Bergamo"),("310444","SAI Treviglio"),("132021","STIE")]:
        assert f'id == "{asset}"' in OSM and op in OSM
    assert '"NeTEx CCISS"' in OSM  # unknown asset still named, not bare Download

def test_ui_never_shows_same_asset_twice():
    assert "shown_resources" in UI
    assert '":cciss-asset:"' in UI
    assert "if (!shown_resources.insert(shown_key).second) continue;" in UI

if __name__ == "__main__":
    test_dedupe_by_cciss_asset_id_not_exact_url()
    test_operator_labels_for_known_assets()
    test_ui_never_shows_same_asset_twice()
    print("3/3 OK")
