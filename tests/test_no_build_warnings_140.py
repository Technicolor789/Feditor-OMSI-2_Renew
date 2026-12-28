from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
def text(p): return (ROOT / p).read_text(encoding="utf-8", errors="ignore")
def test_no_deprecated_crt_outside_helper():
    # Only the files from the 28 Dec 21:00 build log: other files were not
    # recompiled there and are cleaned file by file as their warnings surface.
    files = ["src/routegen/fronts.cpp", "src/routegen/street_look.cpp",
             "src/routegen/omsi_textures.cpp", "src/editor/junction_gen.cpp",
             "include/omsi/perf_profile.hpp", "include/omsi/job_system.hpp",
             "include/omsi/main_thread_watchdog.hpp", "src/ui/map_editor_imgui_panel.cpp",
             "src/ui/detail/preview3d.inc.cpp", "src/ui/detail/ask_dialogs.inc.cpp",
             "src/ui/detail/news_window.inc.cpp", "src/ui/detail/catalog_browser.inc.cpp",
             "src/ui/own_line_window.cpp"]
    bad = []
    for rel in files:
        s = text(rel)
        for token in ("u8path", "std::getenv", "std::fopen", "std::strncat", "std::sscanf"):
            if token in s: bad.append((rel, token))
    assert not bad, bad
def test_helper_uses_safe_forms_and_no_suppression():
    s = text("include/omsi/safe_crt.hpp")
    for token in ("_dupenv_s", "fopen_s", "strncat_s", "sscanf_s"):
        assert token in s
    for p in ("include/omsi/safe_crt.hpp", "src/editor/junction_gen.cpp", "src/ui/map_editor_imgui_panel.cpp"):
        s = text(p)
        assert "_CRT_SECURE_NO_WARNINGS" not in s
        assert "SILENCE_CXX20_U8PATH" not in s
        assert "#pragma warning" not in s
def test_shadow_renames_present():
    s = text("src/editor/junction_gen.cpp")
    for name in ("least_m", "tangent", "ring_n", "dome_h", "approach_dir", "next_arm",
                 "isl_n", "raised_isl", "poly_n", "turn_side", "tangents", "top_kind"):
        assert name in s, name
    assert "std::pair<int, int> key" in text("src/routegen/turns.cpp")
    assert "nrm{-d.y" in text("src/routegen/art.cpp")
    assert "for (const auto node : e.depot)" in text("src/routegen/route_edits.cpp")
def test_unused_params_and_float_cast():
    s = text("src/ui/map_editor_imgui_panel.cpp")
    assert "group_common_header(EditorSidePanel& /*panel*/" in s
    assert "int& /*last_cat_sel*/" in s
    assert "static_cast<int>(visual_m)" in text("src/ui/detail/editor_settings_window.inc.cpp")
