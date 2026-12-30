import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]

def test_c4456_no_shadow_at():
    t = (ROOT / "src/routegen/graph.cpp").read_text(errors="replace")
    assert "const auto at = route_node.find" not in t
    assert "const auto route_it = route_node.find" in t
    assert "route_it->second" in t

def test_ibis_announce_thresholds():
    t = (ROOT / "include/omsi/ibis_announce.hpp").read_text()
    assert "distance_m <= 150.0" in t and "distance_m > 15.0" in t
    assert "distance_m <= 15.0" in t and "doors_open" in t
    assert "Prossima partenza alle ore" in t
    # standalone: no SAPI / PowerShell / file I/O sneaked in
    assert "System.Speech" not in t and "CreateProcess" not in t
    assert "ofstream" not in t

def test_doc_honest_state():
    t = (ROOT / "docs/richieste-amico-r1-r8-stato.md").read_text()
    assert "1600 tile" in t and "non è ancora collegata" in t
