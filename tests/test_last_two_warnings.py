from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
def read(p): return (ROOT / p).read_text(encoding="utf-8")
def test_coop_unused_st_removed():
    s = read("src/app/detail/modules/mod_coop.inc.cpp")
    assert "auto draw_coop_ui = [&]() {\n        auto& ui = *coop_ui;" in s
def test_mesh_lambda_function_types_explicit():
    s = read("src/app/detail/modules/mod_edit_test_mesh.inc.cpp")
    assert "const auto fixed = [](L l) -> std::function<L()>" in s
    assert "const auto face = [&](const std::string& before, int k, const std::string& after) -> std::function<L()>" in s
    assert 'A.push_back({"ui_click_face"' in s
