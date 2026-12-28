"""Second warning wave (28 Dec build log, app/modules): static text checks only.

Sweep of src/ + include/ (own code, src/third_party excluded): no deprecated CRT
calls outside include/omsi/safe_crt.hpp, no global warning suppression, and the
listed shadowing/unused/nodiscard/constant sites are fixed.
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def own_sources():
    for base in ("src", "include"):
        for p in sorted((ROOT / base).rglob("*")):
            if p.suffix not in (".cpp", ".hpp", ".h"):
                continue
            if "third_party" in p.parts:
                continue
            yield p


def code_only(text):
    """Blank comments and string/char literals so tokens in prose do not count."""
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", " ", text)
    text = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
    text = re.sub(r"'(?:\\.|[^'\\])'", "''", text)
    return text


def test_no_deprecated_crt_outside_helper():
    bad = []
    patterns = [r"\bstd::getenv\s*\(", r"(?<![\w:.])getenv\s*\(", r"\b_wgetenv\s*\(",
                r"\bstd::fopen\s*\(", r"(?<![\w:.])fopen\s*\(",
                r"\bstd::sscanf\s*\(", r"(?<![\w:.])sscanf\s*\(",
                r"\bu8path\s*\("]
    for p in own_sources():
        if p.name == "safe_crt.hpp":
            continue
        s = code_only(p.read_text(encoding="utf-8", errors="ignore"))
        for pat in patterns:
            if re.search(pat, s):
                bad.append((str(p.relative_to(ROOT)), pat))
    assert not bad, bad


def test_helper_safe_forms_and_no_suppression():
    s = (ROOT / "include/omsi/safe_crt.hpp").read_text(encoding="utf-8")
    for token in ("_dupenv_s", "_wdupenv_s", "fopen_s", "strncat_s", "sscanf_s",
                  "env_cached", "env_cached_wide", "u8_path"):
        assert token in s, token
    for p in own_sources():
        s = p.read_text(encoding="utf-8", errors="ignore")
        assert "_CRT_SECURE_NO_WARNINGS" not in s, p
        assert "SILENCE_CXX20_U8PATH" not in s, p
        assert "SILENCE_ALL_CXX20" not in s, p


def test_listed_sites_fixed():
    def text(rel):
        return (ROOT / rel).read_text(encoding="utf-8", errors="ignore")

    # C4100 / C4127
    assert "set_debug_origin(const f4f23ma::f4& /*origin*/)" in text("src/gfx/common/rhi.hpp")
    assert "if (false &&" not in text("src/app/detail/modules/mod_path_rails.inc.cpp")
    # C4834 nodiscard discards are explicit
    for rel, stmt in [
        ("src/app/detail/map_editor_run_setup_02.inc.cpp", "(void)map::upsert_global_entrypoint"),
        ("src/app/detail/map_editor_run_loop_01.inc.cpp", "(void)omsi::tt::save_line_ttl"),
        ("src/app/detail/map_editor_run_loop_03.inc.cpp", "(void)panel.terrain_paint_brush"),
        ("src/app/detail/map_editor_run_loop_04.inc.cpp", "(void)map::save_editor_ui_settings"),
    ]:
        assert stmt in text(rel), (rel, stmt)
    # C4189 dead declarations gone
    for rel, name in [
        ("src/app/detail/modules/mod_spline_chain_handles.inc.cpp", "constexpr float kTol = 0.6f"),
        ("src/app/detail/modules/mod_omsi_bus.inc.cpp", "bus_f1_was"),
        ("src/app/detail/modules/mod_omsi_bus.inc.cpp", "ai_cache_objects"),
        ("src/app/detail/map_editor_run_loop_04.inc.cpp", "panel_rail"),
    ]:
        assert name not in code_only(text(rel)), (rel, name)
    # C4456 renames present
    for rel, name in [
        ("src/app/detail/map_editor_run_loop_01.inc.cpp", "make_tile_key"),
        ("src/app/detail/modules/mod_omsi_bus.inc.cpp", "u8_str"),
        ("src/app/detail/modules/mod_ai_traffic.inc.cpp", "tex_file"),
        ("src/app/detail/map_editor_run_loop_04.inc.cpp", "rail_r"),
        ("src/app/detail/modules/mod_beamng_vegetation.inc.cpp", "st_in"),
    ]:
        assert name in text(rel), (rel, name)
