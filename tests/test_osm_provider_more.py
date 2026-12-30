"""More lawful public OSM providers (Ovi 2026-12-30, wiki List of OSM-based services)."""
import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
osm = (ROOT / "src/routegen/osm_data.cpp").read_text()
doc = (ROOT / "docs/provider-osm-fallback.md").read_text()

def test_registry():
    assert "kServers = 6" in osm and "OverpassProvider" in osm
    for host in ("overpass-api.de", "overpass.private.coffee", "overpass.atownsend.org.uk",
                 "overpass.maprva.org", "ethiopia.overpass.openplaceguide.org", "maps.mail.ru"):
        assert host in osm, host
    # aliases deduped: never asked as separate providers
    assert "overpass.kumi.systems/api" not in osm and "h24.atownsend.org.uk/api" not in osm
    # VK suspended on the wiki: registered but disabled
    assert '"VK Maps (sospeso)"' in osm and "false, true, -90" in osm

def test_regional_only_inside_coverage():
    assert "eligible_providers" in osm and "boxes.empty()" in osm
    assert "kProviders[i].global" in osm and "servers_rest_for(eligible)" in osm
    assert "eligible_count" in osm and "!eligible[i]" in osm

def test_gentle_unchanged():
    assert "g_gate_in >= 2" in osm  # max two in flight, whole program
    assert "rest_asked" in osm and "write_rests" in osm

def test_doc_terms():
    for name in ("List of OSM-based services", "atownsend", "MapRVA", "Ethiopia",
                 "sospesa", "BBBike", "robots.txt", "Geofabrik", "ODbL", "MapLark"):
        assert name in doc, name
