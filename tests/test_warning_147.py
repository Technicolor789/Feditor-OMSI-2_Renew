#!/usr/bin/env python3
"""Warning build Windows 1.47: fix mirati, nessuna soppressione globale."""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
def read(p): return (ROOT / p).read_text(encoding="utf-8", errors="replace")

checks = []
def check(name, ok): checks.append((name, bool(ok)))

check("rust: Vec3 inutilizzato rimosso", "#[cfg(test)]\nuse glam::Vec3;" in read("ffi/omsi_vehicle_ffi/src/traffic_smooth.rs"))
car = read("ffi/omsi_vehicle_ffi/src/car_drive.rs")
check("rust: two solo test", "#[cfg(test)]\n    pub two: bool" in car and "#[cfg(test)]\n            two," in car)
for p in ["src/app/detail/modules/mod_omsi_bus.inc.cpp", "src/app/detail/modules/mod_own_cars.inc.cpp",
          "src/app/detail/modules/mod_people.inc.cpp", "src/app/detail/modules/mod_phone.inc.cpp",
          "src/app/detail/modules/mod_play_mode.inc.cpp", "src/app/detail/modules/mod_story.inc.cpp",
          "src/app/detail/modules/mod_story_life.inc.cpp", "src/routegen/route_map_gen.cpp",
          "src/routegen/route_map_gen_catenary.inc.cpp", "src/routegen/route_map_gen_wires.inc.cpp",
          "src/ui/route_import_window.cpp", "src/app/detail/map_editor_run_loop_03.inc.cpp"]:
    t = read(p)
    check(f"{p}: niente getenv/u8path deprecati", "std::getenv(" not in t and "::u8path(" not in t)
for p, needle in [("src/routegen/graph.cpp", "lid_steps"), ("src/routegen/route_edits.cpp", "for (const auto node"),
                  ("src/routegen/route_map_gen_green.inc.cpp", "yard_count"),
                  ("src/routegen/route_map_gen_real.inc.cpp", "full_w"),
                  ("src/routegen/route_map_gen_bays.inc.cpp", "bay_places"),
                  ("src/routegen/route_map_gen_monorail.inc.cpp", "slab_part"),
                  ("src/routegen/route_map_gen_ground.inc.cpp", "roof_share"),
                  ("src/routegen/route_map_gen_prints.inc.cpp", "yard_of_area"),
                  ("src/routegen/route_map_gen_places.inc.cpp", "ornament"),
                  ("src/routegen/route_map_gen_depot.inc.cpp", "far_stops"),
                  ("src/routegen/route_map_gen_rail.inc.cpp", "bridge_decks"),
                  ("src/routegen/route_map_gen_build.inc.cpp", "const bool noted"),
                  ("src/app/detail/modules/mod_minimap.inc.cpp", "arrow_foot")]:
    check(f"{p}: shadowing rinominato {needle}", needle in read(p))
story = read("src/app/detail/modules/mod_story.inc.cpp")
check("story: vp inutilizzati rimossi", story.count("const ImGuiViewport* vp") == 2)
check("phone: sh inutilizzata rimossa", "sh = sb.y" not in read("src/app/detail/modules/mod_phone.inc.cpp"))
updater = read("src/app/updater.cpp")
check("updater/contatore OFF default preservati", 'renew_opt_in("FEDITOR_RENEW_UPDATE_CHECK")' in updater and 'renew_opt_in("FEDITOR_RENEW_COUNT")' in updater)
failed = [n for n, ok in checks if not ok]
for n, ok in checks:
    print(("OK  " if ok else "FAIL"), n)
print(f"{len(checks)-len(failed)}/{len(checks)} OK")
raise SystemExit(1 if failed else 0)
