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
check("art: x interno rinominato px (C4456)", "for (int px = 0; px < W; ++px)" in art and "p.at(px, y)" in art)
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
all_t = hdr + exp + art + city + spl + ed + ph + news
check("nessuna soppressione globale", "_SILENCE" not in all_t and "_CRT_SECURE_NO_WARNINGS" not in all_t and "#pragma warning" not in all_t)

failed = [n for n, ok in checks if not ok]
for n, ok in checks:
    print(("OK  " if ok else "FAIL"), n)
print(f"{len(checks)-len(failed)}/{len(checks)} OK")
raise SystemExit(1 if failed else 0)
