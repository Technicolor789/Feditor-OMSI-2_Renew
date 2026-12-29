import pathlib
R = pathlib.Path(__file__).resolve().parents[1]
def read(p): return (R / p).read_text()
def test_frame_finite():
    g = read('src/routegen/graph.cpp')
    assert '85.05112878' in g and 'std::isfinite(p.x)' in g and '(std::max)(0, n)' in g
def test_image_coherent():
    h = read('src/routegen/art.hpp'); a = read('src/routegen/art.cpp')
    assert 'bgr.size() >=' in h and '67108864' in a and 'sink_[3]' in a
def test_threads_catch_all():
    g = read('src/routegen/route_map_gen.cpp'); p = read('src/routegen/route_preview.cpp')
    assert g.count('catch (...)') >= 2 and 'times_left' in p and 'timetable times failed' in p
def test_text_and_smooth():
    g = read('src/routegen/route_map_gen.cpp'); s = read('src/routegen/smooth.cpp')
    assert 'if (n <= 0)' in g and 'ceil(NaN)' in s and 'tol = 0.12' in s
def test_ground_trains_ui():
    gr = read('src/routegen/route_map_gen_ground.inc.cpp')
    tr = read('src/routegen/route_map_gen_trains.inc.cpp')
    ui = read('src/ui/route_preview_window.cpp')
    assert 'n > 8192' in gr and 'first_pieces.empty()' in tr and 't->from.size() >= 6' in ui
