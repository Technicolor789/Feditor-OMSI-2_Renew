#!/usr/bin/env python3
"""Static checks: OSM preview fallback (Peschiera Borromeo screenshot)."""
import pathlib, sys
root = pathlib.Path(__file__).resolve().parents[1]
rp = (root/"src/routegen/route_preview.cpp").read_text()
hpp = (root/"src/routegen/route_preview.hpp").read_text()
lr = (root/"src/routegen/local_region.cpp").read_text()
lrh = (root/"src/routegen/local_region.hpp").read_text()
ui = (root/"src/ui/route_preview_window.cpp").read_text()
checks = [
 ("geofabrik every batch", "Geofabrik spare FIRST when it is on disk (every batch:" in rp),
 ("no early return before geofabrik", "if (g.b.rels || !g.b.route) return;\n    // Geofabrik" not in rp),
 ("rels filtered bus", "if (g.b.rels)" in rp and "bus_route(r.second.tags)" in rp),
 ("look_up on failure", "look_up_region(s.cache, g.b.boxes)" in rp),
 ("gentle rounds 2", "err, &s.job, 2)" in rp),
 ("italian state", "Riprova strade mancanti" in rp and "respaldo Geofabrik" in rp),
 ("retry impl", "void PreviewJob::retry_streets()" in rp),
 ("retry decl", "void retry_streets();" in hpp),
 ("region cache note", "note_region_cache(s->cache)" in rp and "void note_region_cache" in lr and "note_region_cache" in lrh),
 ("ui retry button", "Riprova strade mancanti (con calma)" in ui),
 ("ui use geofabrik now", "Usa respaldo Geofabrik ora" in ui),
 ("cache stale kept", "nobody answers: as it was" in rp),
]
bad=[n for n,ok in checks if not ok]
for n,ok in checks: print(("OK " if ok else "FAIL ")+n)
sys.exit(1 if bad else 0)
