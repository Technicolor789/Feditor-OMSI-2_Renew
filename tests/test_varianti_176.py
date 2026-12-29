"""Varianti 176 (Ovi 2026-12-29): Percorsi list showed Assago-Pavia,
Pavia-Assago, Pavia-Binasco 21 km and near-identical 30-34 km ways.
Cause: a line's own list (of) bypassed the fresh-ground filter in
search_gtfs, so every GTFS shape became a percorso, including short
workings truncated at an intermediate stop. Fix: filter applies always,
one-off shapes dropped, final dedupe same ends/length/stops."""
import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
osm = (ROOT/'src/routegen/osm_data.cpp').read_text()
def test_no_bypass_for_own_list():
    assert 'if (!of && (h.fresh < 0.25' not in osm
    assert 'if (h.fresh < 0.25 || fresh < 1000) return;' in osm
    assert 'real_short' not in osm  # no frequent-tronco exception (Ovi 2026-12-30)
def test_one_off_shape_not_a_percorso():
    assert 'o->n < 2 && h.fresh < 0.7' in osm
def test_chain_stretches_kept():
    # Lucca-Viareggio-Massa stretches: fresh ground chains on (part=1)
    assert 'kept[i].fresh < 0.7' in osm and 'part_of[kept[i].p] = on[i] ? 1 : 2' in osm
def test_final_dedupe():
    assert 'std::vector<Row> deduped;' in osm
    assert 'g.v.from == r.v.from && g.v.to == r.v.to' in osm
    assert 'std::abs(g.v.stops - r.v.stops) <= 2' in osm
