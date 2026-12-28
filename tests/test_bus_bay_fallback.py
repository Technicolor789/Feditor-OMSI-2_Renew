"""Bus bays / school termini (965 -> Via Milano (scuole), Pioltello, 2026-12-28:
'impossibile posizionarlo sulle strade'). Static checks on the C++."""
import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
prev = (ROOT/'src/routegen/route_preview.cpp').read_text()
match = (ROOT/'src/routegen/match_shape.cpp').read_text()
graph = (ROOT/'src/routegen/graph.cpp').read_text()

def test_preview_fetches_all_service_roads():
    # a bay is often highway=service + service=parking_aisle/driveway, no bus tag
    assert '"|cycleway|service)$\\"]"' in prev
    assert 'way[highway=service][!service]' not in prev

def test_preview_fetches_platforms_and_bus_stations():
    assert 'way[public_transport=platform]' in prev
    assert 'way[amenity=bus_station]' in prev
    assert 'area:highway' in prev

def test_preview_cache_version_bumped():
    # old s1 cache files lack the bays and must not be reused
    assert '"s2"' in prev and '"s1"' not in prev

def test_wanted_way_keeps_signed_bays():
    assert 'public_transport") == "platform"' in prev
    assert 'amenity") == "bus_station"' in prev

def test_match_fallback_from_stops():
    assert 'way_by_stops(osm, at, left_hand ? 1 : 0, v.ref)' in prev
    assert 'recuperata dalle fermate' in prev

def test_snap_wider_only_where_lost():
    assert 'constexpr double kFar = 45;' in match
    assert 'constexpr double kFarBay = 90;' in match
    assert 'may[k].empty() && !may_far[k].empty()' in match
    assert 'piazzola bus?' in match

def test_drivable_area_bus_bay():
    assert 'const bool bay =' in graph
    assert 'tag(t, "area") != "yes" || bay' in graph
    assert 'area:highway' in graph
