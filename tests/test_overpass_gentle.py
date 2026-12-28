"""Overpass gentleness: mirrors must not be hammered (Ovi log 2026-12-28:
WinHttpSendRequest failed, 504s, 676-tile preview). Static checks on the C++."""
import pathlib, re
ROOT = pathlib.Path(__file__).resolve().parents[1]
osm = (ROOT/'src/routegen/osm_data.cpp').read_text()
prev = (ROOT/'src/routegen/route_preview.cpp').read_text()
def test_gate_two_in_flight():
    assert 'g_gate_in >= 2' in osm and 'Gate gate;' in osm
def test_resting_server_not_asked():
    assert 'tutti i server liberi stanno riposando' in osm
    assert 'rest > 0' in osm and 'earliest' in osm
def test_backoff_grows_capped_jitter():
    assert 'int wait = 4000' in osm and '(std::min)(wait * 2, 60000)' in osm and 'jitter' in osm
def test_rest_by_failure():
    assert 'resp.status == 504' in osm and '? 90' in osm and 'resp.status == 0 ? 45' in osm
def test_small_batches():
    assert 'constexpr std::size_t kPer = 8;' in prev
    assert 'constexpr std::size_t kPer = 3;' in osm
    assert 's->fetching < 2' in prev
def test_atomic_cache():
    assert 'write_cache_atomic' in osm and '.part' in prev
def test_italian_status_log():
    assert 'senza martellare i mirror' in osm and 'lo lascio riposare' in osm
