#!/usr/bin/env python3
"""Merge upstream 1.47 (supersede 1.46) into Renew: Renew behaviour must survive."""
import pathlib, sys
root = pathlib.Path(__file__).resolve().parents[1]
def read(p):
    f = root / p
    return f.read_text(encoding="utf-8", errors="ignore") if f.exists() else ""
checks = []
def chk(name, cond): checks.append((name, bool(cond)))

chk("version 1.47", '"1.47"' in read("include/omsi/editor_version.hpp"))
chk("news version 1.47", 'kNewsVersion = "1.47"' in read("include/omsi/updater.hpp"))
chk("updater+counter off by default in Renew",
    "FEDITOR_RENEW_UPDATE_CHECK" in read("include/omsi/updater.hpp")
    and "FEDITOR_RENEW_COUNT" in read("include/omsi/updater.hpp"))
chk("proton upstream", "proton" in read("include/omsi/proton_map.hpp").lower()
    and (root / "src/proton/export.cpp").exists() and (root / "src/ui/proton_window.cpp").exists())
chk("old lines upstream + pdf storico Renew",
    "old_lines" in read("src/routegen/osm_data.cpp") and "pdf_timetable" in read("src/routegen/osm_data.cpp"))
chk("route import Renew CCISS/Lombardia + upstream old lines",
    "kCcissNetAssetUrl" in read("src/ui/route_import_window.cpp")
    and "draw_old" in read("src/ui/route_import_window.cpp")
    and "draw_lombardia_sources" in read("src/ui/route_import_window.cpp"))
chk("city models/spline pack upstream",
    (root / "src/routegen/city_models.cpp").exists() and (root / "src/routegen/spline_pack.cpp").exists())
chk("tyre sound upstream", (root / "ffi/omsi_vehicle_ffi/src/tyre_sound.rs").exists())
chk("no conflict markers", not any("<<<<<<<" in read(str(p.relative_to(root)))
    for p in root.rglob("*") if p.is_file() and p.suffix in {".cpp", ".hpp", ".h", ".rs", ".md", ".txt", ".patch", ".inc"}))
chk("readme Renew links", "cambiamenti-renew-it" in read("README.md"))
failed = [n for n, ok in checks if not ok]
for n, ok in checks: print(("OK " if ok else "FAIL ") + n)
print(f"{len(checks)-len(failed)}/{len(checks)}")
sys.exit(1 if failed else 0)
