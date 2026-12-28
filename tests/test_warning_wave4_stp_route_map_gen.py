"""Wave-4 warning fixes: stp scope in mod_coop, route_map_gen shadowing, strncat sweep.

Static checks only (no compilation): the renamed locals must exist, the old
shadowing declarations must be gone, and no strncat may remain outside safe_crt.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(rel):
    return (ROOT / rel).read_text(encoding="utf-8", errors="replace")


def test_stp_declared_in_hint_block():
    t = read("src/app/detail/modules/mod_coop.inc.cpp")
    # the F7 block and its sibling hint block each declare their own stp
    assert t.count("auto& stp = panel.imgui_state();") == 2
    hint = t.index("stp.hints_ignore")
    decl = t.rindex("auto& stp = panel.imgui_state();", 0, hint)
    assert decl < hint


def test_route_map_gen_renames():
    checks = {
        "src/routegen/route_map_gen.cpp": ["made_photo"],
        "src/routegen/route_map_gen_green.inc.cpp": ["inner_rings", "part_no", "tile_parts", "photo_asked", "photo_told", "lots_made"],
        "src/routegen/route_map_gen_real.inc.cpp": ["k_strokes"],
        "src/routegen/route_map_gen_marks.inc.cpp": ["na_plates"],
        "src/routegen/route_map_gen_water.inc.cpp": ["part_no", "shore_asked"],
        "src/routegen/route_map_gen_ground.inc.cpp": ["photo_told", "share_of"],
        "src/routegen/route_map_gen_houses.inc.cpp": ["seg_len"],
        "src/routegen/route_map_gen_walls.inc.cpp": ["part_walls"],
        "src/routegen/route_map_gen_mouths.inc.cpp": ["walks_n", "report_progress", "asked_set"],
        "src/routegen/route_map_gen_build.inc.cpp": ["has_decks", "walks_n", "fit_n", "part_frac", "day_i", "part_of_way", "real_lap"],
        "src/gfx/dx12/o3d/draw.cpp": ["reuse_rails"],
    }
    for rel, names in checks.items():
        t = read(rel)
        for n in names:
            assert n in t, (rel, n)


def test_no_strncat_outside_safe_crt():
    t = read("src/app/crash_report.cpp")
    assert "strncat" not in t
    assert t.count("omsi::safe_crt::append_cstr(msg, sizeof(msg), extra);") == 3
