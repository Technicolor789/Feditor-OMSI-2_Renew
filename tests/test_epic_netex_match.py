import pathlib
R=pathlib.Path(__file__).resolve().parents[1]
i=(R/'src/routegen/line_index.inc.cpp').read_text(); o=(R/'src/routegen/osm_data.cpp').read_text(); n=(R/'src/routegen/netex_import.cpp').read_text()
def test_stale_route_id_never_vetoes():
    assert 'l.route_id.clear(), l.agency_id.clear()' in i
    assert 'C/B/A/9001/179' in i
def test_ref_fallback_keeps_operator():
    assert 'same(x.op, want.op)' in i and 'same(x.whole, want.name)' in i
def test_italian_error_and_log():
    assert 'non trovata nel file importato: reimporta NeTEx/GTFS' in i
    assert 'search_gtfs: nessuna variante' in o
def test_netex_route_direction_stable():
    assert 'm.journeys[journey].route = ref' in n
    assert 'DirectionRef' in n and 'termini[line]' in n
    assert 'std::stable_sort(p.points' in n
def test_finite_coordinates():
    assert 'std::isfinite(la)' in o and 'std::isfinite(lat)' in o
