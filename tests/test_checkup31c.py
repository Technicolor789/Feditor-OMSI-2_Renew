import pathlib
root=pathlib.Path(__file__).resolve().parents[1]
def r(p): return (root/p).read_text()
checks=[
 ("cfg name guard", '[name]")[0].empty()' in r("src/map/omsi_map_loader.cpp")),
 ("cfg friendly guard map", '[friendlyname]")[0].empty()' in r("src/map/omsi_map_loader.cpp")),
 ("cfg friendly guard sco", '[friendlyname]")[0].empty()' in r("src/sco/sco_loader.cpp")),
 ("netex weekend", 'v.find("weekend")' in r("src/routegen/netex_import.cpp") and "d.days[5] = d.days[6] = true" in r("src/routegen/netex_import.cpp")),
 ("netex known only recognised", "if (recognised) d.known = true" in r("src/routegen/netex_import.cpp")),
 ("import button disabled", "BeginDisabled(s.gtfs_url_job.valid())" in r("src/ui/route_import_window.cpp")),
 ("preview split only 400", "depth < 2 && status == 400" in r("src/routegen/route_preview.cpp") and "status == 400 || status == 0" not in r("src/routegen/route_preview.cpp")),
 ("generation split only 400", "depth < 2 && status == 400" in r("src/routegen/osm_data.cpp") and "status == 400 || status == 0" not in r("src/routegen/osm_data.cpp")),
 ("generation probe cache", "corrupt cache parsed aside" in r("src/routegen/osm_data.cpp")),
 ("retry-after honoured", "Retry-After honoured" in r("src/routegen/osm_data.cpp") and "Retry-After honoured" in r("src/routegen/route_preview.cpp")),
 ("test targets W4 utf8", "_feditor_test" in r("CMakeLists.txt") and "/utf-8" in r("CMakeLists.txt")),
]
for n,ok in checks: print(n,"OK" if ok else "FAIL")
assert all(ok for _,ok in checks); print(f"{len(checks)}/{len(checks)} OK")
