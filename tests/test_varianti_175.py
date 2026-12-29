"""Varianti/fermate 175 (Ovi 2026-12-29, PDF ufficiale AGI).

Official PDF: 5 orario stops (Pavia, Certosa, Casarile, Binasco, Milano),
NS = no stop; itinerario has 14
stops. Feditor showed 30.6 km/6 fermate and 30.3 km/5 fermate plus tronchi
Milano-Binasco / Binasco-Pavia.

Two distinct causes, two fixes:
1. NeTEx conversion took TimetabledPassingTime alone (the 5 timepoints)
   and ignored JourneyPattern points (the 14 itinerario stops): real
   intermediate stops were lost. Merge the pattern segment between first
   and last passing stop (segment bound = never stretched past the stops
   its passing times prove), skip NS timing points and boarding=alighting=
   false points, interpolate intermediate hours, mark timepoint=0.
2. Correction (Ovi, expert, 2026-12-30): Binasco-Pavia starting at
   Binasco does not exist in reality. Re-reading the PDF columns, the
   corse are whole-line, NS included, not tronchi. The frequent-tronco
   exception added at 900eab5 is removed: repetition in a feed is not
   proof of a real intermediate terminus. Varianti are only real line
   termini / ways going somewhere new; intermediate tronchi are out,
   however often repeated.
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

def test_no_frequent_tronco_exception():
    assert 'real_short' not in osm
    assert 'if (h.fresh < 0.25 || fresh < 1000) return;' in osm
    assert 'o->n < 2 && h.fresh < 0.7' in osm  # one-off still dropped
    assert 'Binasco-Pavia starting' in osm and 'does not exist in reality' in osm

def _kept(n, fresh_ratio, fresh_m):
    if fresh_ratio < 0.25 or fresh_m < 1000:
        return False
    if n < 2 and fresh_ratio < 0.7:
        return False
    return True

def test_175_cases():
    # Binasco-Pavia / Milano-Binasco tronco: out, however often repeated
    # (Ovi: it does not exist; PDF corse are whole-line, NS included)
    assert not _kept(n=20, fresh_ratio=0.0, fresh_m=0)
    assert not _kept(n=40, fresh_ratio=0.0, fresh_m=0)
    assert not _kept(n=1, fresh_ratio=0.0, fresh_m=0)
    # near-identical full-length duplicate, however often run: dropped here
    # (and by final same-ends dedupe)
    assert not _kept(n=30, fresh_ratio=0.02, fresh_m=600)
    # real branch / way going somewhere new: kept
    assert _kept(n=10, fresh_ratio=0.5, fresh_m=8000)
