#!/usr/bin/env python3
"""Warning del log build Renew 1.46 (30/12/2026): fix mirati, nessuna soppressione globale."""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
def read(p): return (ROOT / p).read_text(encoding="utf-8", errors="replace")

checks = []
def check(name, ok): checks.append((name, bool(ok)))

hdr = read("include/omsi/path_utf8.hpp")
check("helper path_from_utf8 da u8string", "path_from_utf8" in hdr and "std::u8string(s.begin(), s.end())" in hdr)
for p in ["src/proton/import.cpp", "src/proton/export.cpp", "src/ui/proton_window.cpp"]:
    t = read(p)
    check(f"{p}: niente fs::u8path deprecata", "fs::u8path(" not in t and "path_from_utf8(" in t)
exp = read("src/proton/export.cpp")
check("export: same locale rinominata winding_vote (C4458)", "double winding_vote = 0;" in exp and "double same = 0;" not in exp)
check("export: membro same intatto", "std::map<std::uint64_t, std::pair<std::string, bool>> same;" in exp)
art = read("src/routegen/art.cpp")
check("art: loop packed pix_x, px esterno intatto (C4456)", "for (int pix_x = 0; pix_x < W; ++pix_x)" in art and "p.at(pix_x, y)" in art and "const double px = W / w" in art and "for (int px = 0;" not in art)
city = read("src/routegen/city_models.cpp")
check("city_models: uv double->float esplicito (C4244)", "f.uv.push_back(static_cast<float>(n))" in city and "f.uv.assign(v.begin(), v.end())" not in city)
spl = read("src/spline/spline_geometry.cpp")
check("spline_geometry: profile_rev maybe_unused (C4189)", "[[maybe_unused]] const bool profile_rev" in spl)
ed = read("src/editor/editor_omsi_tools.cpp")
check("editor_omsi_tools: kLm locale duplicata rimossa (C4459)", ed.count("constexpr int kLm = 256;") == 1)
ph = read("src/ui/detail/spline_creator_phase2.inc.cpp")
check("spline_creator: parametro st senza nome (C4100)", "load_file_hbitmap(CreatorState*, " in ph)
check("spline_creator: rx inutilizzata rimossa (C4189)", "const float rx =" not in ph and "const float ry =" in ph)
news = read("src/ui/detail/news_window.inc.cpp")
check("news: getenv -> safe_crt::env_set (C4996)", 'safe_crt::env_set("FEDITOR_TEST_SUPPORT")' in news and "std::getenv" not in news)

skins = read("src/routegen/route_map_gen_skins.inc.cpp")
check("skins: part locale rinominata skin_part (C4458)", "int skin_part = 0;" in skins and "int part = 0;" not in skins and "skin_part++" in skins)
for pth, env in [("src/app/detail/modules/mod_tyre_sound.inc.cpp", "FEDITOR_TYRE_LOG"),
                 ("src/app/detail/modules/mod_ai_traffic.inc.cpp", "OMSI_TRACE_AI_TILT"),
                 ("src/app/detail/modules/mod_parked_cars.inc.cpp", "OMSI_AI_TRAFFIC"),
                 ("src/app/detail/map_editor_run_loop_04.inc.cpp", "FEDITOR_TEST_BOARD")]:
    t = read(pth)
    check(f"{pth}: getenv -> safe_crt::env_cached (C4996)", f'omsi::safe_crt::env_cached("{env}")' in t and "std::getenv" not in t)
ai = read("src/app/detail/modules/mod_ai_traffic.inc.cpp")
check("ai_traffic: s_tilt dichiarata una volta sola (C4456)", ai.count("static const bool s_tilt =") == 1)
suelo = read("src/app/detail/modules/mod_edit_test_suelo.inc.cpp")
check("suelo: niente default return (C4702)", "default: return;" not in suelo)
check("suelo: ultimo case break verso return dopo switch (C4702 vero)", "finish();\n            break;" in suelo and "return; // (the last phase breaks out above" in suelo and "return finish();" not in suelo.split("case 73:")[1])
sco = read("src/sco/sco_loader.cpp")
check("sco: j interno tag rinominato tag_j, j esterno intatto (C4456)", "for (std::size_t tag_j = i + 1; tag_j < lines.size(); ++tag_j)" in sco and "std::size_t j = i + 1;" in sco and sco.count("            std::size_t j = i + 1;\n") == 1)
all_t = hdr + exp + art + city + spl + ed + ph + news + skins + ai + suelo + sco
check("nessuna soppressione globale", "_SILENCE" not in all_t and "_CRT_SECURE_NO_WARNINGS" not in all_t and "#pragma warning" not in all_t)
failed = [n for n, ok in checks if not ok]
for n, ok in checks:
    print(("OK  " if ok else "FAIL"), n)
print(f"{len(checks)-len(failed)}/{len(checks)} OK")
raise SystemExit(1 if failed else 0)
