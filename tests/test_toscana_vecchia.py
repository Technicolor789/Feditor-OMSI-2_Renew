#!/usr/bin/env python3
"""Toscana vecchia pack: catalogued facts, printed period decides."""
import pathlib, sys
root = pathlib.Path(__file__).resolve().parents[1]
def read(p): return (root / p).read_text(encoding="utf-8", errors="ignore")
checks = []
def chk(name, cond): checks.append((name, bool(cond)))

cat = read("include/omsi/toscana_vecchia_catalog.hpp")
chk("26 pdf pack noted, originals not republished",
    "26 timetable PDFs" in cat and "NOT republished" in cat)
chk("green Lazzi 2005-2006", "01/9/2005 al 30/6/2006" in cat and "Lazzi (VaiBus)" in cat)
chk("green VaiBus 2007-2008", "01/9/2007 al 30/6/2008" in cat and '"VaiBus"' in cat)
chk("yellow undated never year", "start_year;             // 0 = no printed year period (yellow)" in cat
    and "undated_for" in cat)
chk("yellow C233/CR002/E26/E27/E28", all(x in cat for x in ["C233", "CR002", "E26", "CP535", "CK545"]))
chk("no AT/CTT as 2005 operator", "Autolinee Toscane" not in cat)

hist = read("include/omsi/historical_year.hpp")
chk("catalog merged into proven_routes", "toscana_vecchia::proven_for" in hist)
chk("bagni di lucca versilia era", '"bagni di lucca"' in hist)

ui = read("src/ui/historical_create_window.cpp")
chk("undated yellow in UI", "undated_for(city)" in ui and "senza anno stampato" in ui)
chk("bagni centre for generation", '"bagni di lucca", 44.0100, 10.5900' in ui)

failed = [n for n, ok in checks if not ok]
for n, ok in checks: print(("OK " if ok else "FAIL ") + n)
print(f"{len(checks)-len(failed)}/{len(checks)}")
sys.exit(1 if failed else 0)
