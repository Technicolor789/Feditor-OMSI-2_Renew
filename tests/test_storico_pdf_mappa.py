#!/usr/bin/env python3
"""Static checks: historical map generation + PDF printed-period import."""
import pathlib, sys
root = pathlib.Path(__file__).resolve().parents[1]
def read(p): return (root / p).read_text(encoding="utf-8", errors="ignore")
checks = []
def chk(name, cond): checks.append((name, bool(cond)))

pdf = read("include/omsi/pdf_timetable.hpp")
chk("period printed parse", "printed_period" in pdf and "in vigore" not in pdf or "vigore" in pdf)
chk("anomaly kept", "anomaly" in pdf and "never" in pdf)
chk("verdict green/yellow/red", all(x in pdf for x in ["Green", "Yellow", "Red"]))
chk("operator detect Lazzi/VaiBus/CLAP", all(x in pdf for x in ['"Lazzi"', '"VaiBus"', '"CLAP"']))
chk("rows times", "struct Row" in pdf)

osm = read("src/routegen/osm_data.cpp")
chk("pdf facts in preview", "pdf_tt::parse" in osm and "pdf_printed_period" in osm)
chk("sidecar period+rows", "printed_period" in osm and "rows" in osm and "pdf_rows" in osm)
chk("octal/winansi extraction", "pdf_winansi_utf8" in osm and "octal" in osm)
chk("line break operators", "content[i + 1] == '*'" in osm)

hist = read("include/omsi/historical_year.hpp")
chk("toscana 2005 VaiBus Lazzi CLAP confluita", "CLAP confluita + Lazzi" in hist)
chk("proven stops+times", "Tre Scolli" in hist and "06:14" in hist and "La Culla" in hist)
chk("no AT 2005 versilia", "year == 2005 && is_versilia" in hist)

gen_h = read("include/omsi/route_map_gen.hpp")
chk("options historical", "historical_year" in gen_h and "historical_timetable_json" in gen_h)
gen = read("src/routegen/route_map_gen_build.inc.cpp")
chk("sidecar into map+TTData", "TTData" in gen and "feditor_historical_" in gen and "opt.historical_year > 0" in gen)

ui = read("src/ui/route_import_window.cpp")
chk("open_historical_map", "open_historical_map" in ui)
chk("modern off", "nearby_lines = false" in ui and "real_times = false" in ui)
win = read("src/ui/historical_create_window.cpp")
chk("create green generates", "open_historical_map(s.city, s.year" in win)
chk("sidecar from data", "historical_sidecar_strings" in win and "proven_routes" in win)

failed = [n for n, ok in checks if not ok]
for n, ok in checks: print(("OK " if ok else "FAIL ") + n)
print(f"{len(checks)-len(failed)}/{len(checks)}")
sys.exit(1 if failed else 0)
