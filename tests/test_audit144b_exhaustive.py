import pathlib
R=pathlib.Path(__file__).resolve().parents[1]
u=(R/'src/ui/route_preview_window.cpp').read_text(); p=(R/'src/routegen/route_preview.cpp').read_text(); g=(R/'src/routegen/route_map_gen.cpp').read_text()
def test_ui(): assert 'seg + 1 < st.pts.size() && seg + 1 < st.nodes.size() && seg < st.on.size()' in u and 'if (s.sel.empty()) return;' in u
def test_preview(): assert 'bool valid(Seg s)' in p and 'EditSeg{0, 0}' in p
def test_terrain(): assert 'std::isfinite(lat)' in g and 'ground[k] = std::move(h)' in g and '61 * 61' in g
def test_workload(): assert 'allowed_single_shot' in u and 'kBlockTiles' in u
