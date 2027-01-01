"""Merge upstream 1.47 into Renew: Renew behaviour must survive."""
import pathlib
ROOT=pathlib.Path(__file__).resolve().parents[1]
def read(p): return (ROOT/p).read_text(encoding="utf-8",errors="ignore")
checks=[]
def chk(name,ok): checks.append((name,ok)); print(("OK " if ok else "FAIL ")+name)
chk("version 1.47", '"1.47"' in read("include/omsi/editor_version.hpp"))
chk("news version 1.47", 'kNewsVersion = "1.47"' in read("include/omsi/updater.hpp"))
chk("updater+counter off", "FEDITOR_RENEW_UPDATE_CHECK" in read("src/app/updater.cpp") and "FEDITOR_RENEW_COUNT" in read("src/app/updater.cpp"))
chk("storico vero no plusminus3", "year < a || year > b" in read("src/routegen/old_lines.inc.cpp"))
chk("tile provider txt", "provider-tile" in read("src/ui/map_editor_imgui_panel.cpp"))
chk("gtfs pdf box", "pdf_url" in read("src/ui/route_import_window.cpp"))
chk("anti-crash missing tiles", "missing_tiles() == 0" in read("src/ui/route_preview_window.cpp"))
print(f"{sum(ok for _,ok in checks)}/{len(checks)}")
raise SystemExit(0 if all(ok for _,ok in checks) else 1)
