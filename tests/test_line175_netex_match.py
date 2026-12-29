import pathlib
R=pathlib.Path(__file__).resolve().parents[1]
h=(R/'src/routegen/osm_data.hpp').read_text()
i=(R/'src/routegen/line_index.inc.cpp').read_text()
o=(R/'src/routegen/osm_data.cpp').read_text()
def test_index_carries_ids():
    assert 'std::string route_id, agency_id;' in h
    assert 'x.l.route_id = id;' in i and 'x.l.agency_id = aid;' in i
    assert 'flat(e.l.route_id)' in i  # persisted in index TSV
def test_exact_route_id_wins():
    assert 'same_id' in o and 'trimmed(r[0]) == trimmed(of->route_id)' in o
def test_normalized_fallback():
    assert 'norm(ref) != norm(of->ref)' in o
    assert 'norm(firm_of(r[4])) != norm(of->op)' in o
def test_ways_of_ladder_175():
    assert 'l.op.clear()' in i
    assert 'search_gtfs(zip, l.ref' in i
    assert 'ref_key(x.ref) != ref_key(l.ref)' in i
