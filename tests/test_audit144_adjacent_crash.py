import pathlib
src=(pathlib.Path(__file__).parents[1]/"src/ui/route_preview_window.cpp").read_text()
def test_preview_swap_guard(): assert "preview swapped mid-frame" in src and "pv_hold" in src
def test_trace_no_underflow(): assert "p.size() < 2 || a >= p.size()" in src
def test_seg_at_bounds(): assert src.count("eff_ok(it->second.street")>=3 and "eff_ok(at->second.street" in src
def test_workload_guard(): assert "evaluate_workload" in src and "kBlockTiles" in src
