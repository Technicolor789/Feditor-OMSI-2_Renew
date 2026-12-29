"""Varianti/fermate 175 (Ovi 2026-12-29, PDF ufficiale AGI).

Official PDF: 5 orario stops (Pavia, Certosa, Casarile, Binasco, Milano),
NS = no stop, some corse really start/end at Binasco; itinerario has 14
stops. Feditor showed 30.6 km/6 fermate and 30.3 km/5 fermate plus tronchi
Milano-Binasco / Binasco-Pavia.

Two distinct causes, two fixes:
1. NeTEx conversion took TimetabledPassingTime alone (the 5 timepoints)
   and ignored JourneyPattern points (the 14 itinerario stops): real
   intermediate stops were lost. Merge the pattern segment between first
   and last passing stop (segment bound = a Binasco short working is not
   stretched to Pavia), skip NS timing points and boarding=alighting=
   false points, interpolate intermediate hours, mark timepoint=0.
2. Variant fresh-ground filter (184b0ae) dropped every tronco, including
   scheduled Binasco short workings. A tronco repeated often (>=4 trips
   and >=25% of the most-run way, one shared terminus, clearly shorter)
   is real and stays; rare/one-off pieces and same-ends duplicates go.
"""
import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
osm = (ROOT / 'src/routegen/osm_data.cpp').read_text()
netex = (ROOT / 'src/routegen/netex_import.cpp').read_text()

def test_netex_merges_pattern_segment_not_full_pattern():
    assert 'for (int k = at.front(); k <= at.back(); ++k)' in netex
    assert 'merged_intermediate' in netex

def test_netex_ns_stops_not_readded():
    assert 'pt.timing_known && pt.timing' in netex
    assert '(!pt.boarding && !pt.alighting)' in netex
    assert '"IsTimingPoint"' in netex and '"ForBoarding"' in netex

def test_netex_intermediate_hours_interpolated_timepoint0():
    assert 'stop_sequence,timepoint' in netex
    assert '(seq[i].timed ? "1" : "0")' in netex
    assert 'Intermediate stops have no orario: interpolate' in netex

def test_real_short_working_kept_rare_piece_dropped():
    assert 'const bool real_short = o->n >= 4 && o->n * 4 >= most' in osm
    assert 'near_to(h.a, kept[0].a) != near_to(h.z, kept[0].z)' in osm
    assert 'if ((h.fresh < 0.25 || fresh < 1000) && !real_short) return;' in osm
    assert 'o->n < 2 && h.fresh < 0.7' in osm  # one-off still dropped

def _kept(n, most, fresh_ratio, fresh_m, size_ratio, shared_one_end):
    real_short = n >= 4 and n * 4 >= most and size_ratio < 0.85 and shared_one_end
    if (fresh_ratio < 0.25 or fresh_m < 1000) and not real_short:
        return False
    if n < 2 and fresh_ratio < 0.7:
        return False
    return True

def test_175_cases():
    # Milano-Binasco tronco, scheduled often (PDF Binasco starts/ends): kept
    assert _kept(n=20, most=40, fresh_ratio=0.0, fresh_m=0, size_ratio=13.8/30.3, shared_one_end=True)
    # same tronco as a one-off/rare shape: invented duplicate, dropped
    assert not _kept(n=1, most=40, fresh_ratio=0.0, fresh_m=0, size_ratio=13.8/30.3, shared_one_end=True)
    assert not _kept(n=3, most=40, fresh_ratio=0.0, fresh_m=0, size_ratio=13.8/30.3, shared_one_end=True)
    # near-identical full-length duplicate, however often run: dropped here
    # (and by final same-ends dedupe)
    assert not _kept(n=30, most=40, fresh_ratio=0.02, fresh_m=600, size_ratio=0.99, shared_one_end=False)
    # real branch going somewhere new: kept
    assert _kept(n=10, most=40, fresh_ratio=0.5, fresh_m=8000, size_ratio=0.9, shared_one_end=True)
