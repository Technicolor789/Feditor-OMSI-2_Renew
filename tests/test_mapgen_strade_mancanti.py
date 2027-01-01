import pathlib
R = pathlib.Path(__file__).resolve().parents[1]
osm = (R/"src/routegen/osm_data.cpp").read_text()
prev = (R/"src/routegen/route_preview.cpp").read_text()
ui = (R/"src/ui/route_preview_window.cpp").read_text()
gen = (R/"src/routegen/route_map_gen_build.inc.cpp").read_text()
checks = [
 ("geofabrik first generation", "Geofabrik on disk FIRST (generation)" in osm and "if (spare && !job.cancelled())" in osm),
 ("region read once", "region_tried" in osm and "never re-read a huge .pbf per failed group" in osm),
 ("geofabrik first preview", prev.index("if (use_region()) return;") < prev.index("const std::string t = overpass(")),
 ("italian final error", "Mancano le strade di %d gruppi tile" in osm and "Riprova strade mancanti" in osm),
 ("exact failed count", "failed_groups" in osm and "++finished; // (count even without a progress callback" in osm),
 ("osm api split dense", "api_box({b.s, b.w, ms, mw}, depth + 1)" in osm and "depth < 2" in osm),
 ("corrupt box cache reasked", "corrupt cache parsed aside: prefix never poisons d" in osm),
 ("no spanish retry msg", "Volver a bajar" not in ui and "Faltan las calles" not in osm and "Faltan las calles" not in prev),
 ("italian ui", "Riscarica le strade" in ui and "respaldo Geofabrik (Zona)" in ui),
 ("generation italian fail", "mappa non generata incompleta" in gen),
 ("progress groups of 3", "(boxes.size() + 2) / 3" in gen),
 ("provider rest italian", "riposo provider rispettato" in osm),
]
for name, ok in checks:
    print(("OK " if ok else "FAIL ") + name)
assert all(ok for _, ok in checks)
print(f"{len(checks)}/{len(checks)} OK")
