"""OSM provider fallback (Ovi 2026-12-29: 8 tiles missing, OSM not answering).
Static checks: deduped mirrors, Geofabrik spare wired into preview, gentle rules."""
import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
osm = (ROOT/'src/routegen/osm_data.cpp').read_text()
prev = (ROOT/'src/routegen/route_preview.cpp').read_text()
win = (ROOT/'src/ui/route_preview_window.cpp').read_text()
doc = (ROOT/'docs/provider-osm-fallback.md').read_text()
def test_mirrors_deduped():
    assert 'overpass.private.coffee' in osm and 'overpass.kumi.systems/api' not in osm
    assert 'overpass-api.de' in osm and 'maps.mail.ru' in osm and 'kServers = 3' in osm
def test_identifying_user_agent():
    for s in (osm, prev):
        assert 'Feditor-Renew/1.44 (+https://github.com/Technicolor789/Feditor-OMSI-2_Renew)' in s
def test_preview_uses_geofabrik_spare():
    assert 'region_covers(s.cache, g.b.boxes)' in prev and 'read_region(s.cache, g.b.boxes' in prev
    assert 'look_up_region(s.cache, g.b.boxes)' in prev
def test_offer_button():
    assert 'rg::download_region()' in win and 'Respaldo Geofabrik' in win
def test_gentle_rules_kept():
    assert 'g_gate_in >= 2' in osm and 'senza martellare i mirror' in osm
def test_doc_providers():
    for name in ('Private.coffee','VK Maps','Geofabrik','ODbL','Scartati'):
        assert name in doc
