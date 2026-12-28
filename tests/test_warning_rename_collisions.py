import pathlib,re
ROOT=pathlib.Path(__file__).resolve().parents[1]
def read(p): return (ROOT/p).read_text(errors='ignore')
def test_coop_hint_uses_panel_state_not_street_tools():
    t=read('src/app/detail/modules/mod_coop.inc.cpp')
    assert 'auto& stp = panel.imgui_state();' in t
    assert 'stp.hints_ignore' in t and 'stp.hint_text' in t
    assert not re.search(r'(?<![\w.])st\.hint',t)
def test_loop04_frame_height_not_coop_lambda():
    t=read('src/app/detail/map_editor_run_loop_04.inc.cpp')
    assert not re.search(r'\bfh\b',t)
    assert 'fw / frame_h' in t
def test_suelo_distance_not_shadowing_diff():
    t=read('src/app/detail/modules/mod_edit_test_suelo.inc.cpp')
    assert t.count('d_home')==3
    assert 'd_far = std::hypot' in t
