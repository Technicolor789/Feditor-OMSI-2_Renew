#!/usr/bin/env python3
"""Plan a real Toscana OMSI 2 map: OSM roads/buildings/stops + aerial.

Anno+città chooses historical lines; the *place* comes from OpenStreetMap
(roads, buildings, stops, landuse, water, rail) and licensed aerial
imagery as ground texture/reference. This planner only computes bbox,
OMSI tile count, layer queries and licence notes -- it downloads
nothing and invents no geometry.

OMSI 2 tiles are 300 m x 300 m. A whole city is therefore generated
around the chosen line corridor first (buffer around stops/route),
not as an unbounded full-city dump.
"""
from __future__ import annotations
import argparse, json, math, sys

TILE_M = 300
# Crash guard (Ovi, 28 Dec 2026): route preview with 3595 tiles closed the
# exe while downloading streets. Never generate unbounded areas in one go.
SAFE_TILES = 400        # one phase, normal PCs
WARN_TILES = 900        # warn + phased corridor generation
BLOCK_TILES = 1600      # refuse single-shot; split corridor into phases
PHASE_TILES = 100       # max tiles per generation phase / log checkpoint
CORRIDOR_BUFFER_M = 600 # around route/stops, not whole-city bbox

def tile_guard(total_tiles: int) -> dict:
    if total_tiles <= SAFE_TILES:
        level, ok = "verde", True
        msg = "Area sicura: generazione in una fase."
    elif total_tiles <= WARN_TILES:
        level, ok = "giallo", True
        msg = "Area grande: generazione a fasi sul corridoio linea, salvataggio a ogni fase."
    elif total_tiles <= BLOCK_TILES:
        level, ok = "rosso", True
        msg = "Molti tile: generazione a fasi da 100 tile sul corridoio linea, salvataggio a ogni fase. Sopra 1600 tile viene bloccata."
    else:
        level, ok = "rosso-bloccato", False
        msg = ("Bloccato anti-crash: migliaia di tile chiudono l'exe. "
               "Scegli una linea, buffer corridoio 600 m, fasi da 100 tile con log.")
    phases = math.ceil(total_tiles / PHASE_TILES) if total_tiles else 0
    return {"level": level, "allowed_single_shot": ok, "total_tiles": total_tiles,
            "safe_tiles": SAFE_TILES, "warn_tiles": WARN_TILES,
            "block_tiles": BLOCK_TILES, "phase_tiles": PHASE_TILES,
            "phases_needed": phases, "corridor_buffer_m": CORRIDOR_BUFFER_M,
            "message_it": msg,
            "log": "Scrivi log a ogni fase (tile fatti/totali, strade scaricate); "
                   "se l'exe si chiude, riparti dall'ultima fase salvata, non da zero."}

def phase_plan(total_tiles: int, phase_done: int = 0) -> dict:
    """Resumable phased generation plan (crash checkpoint).

    Each phase is at most PHASE_TILES tiles; after a crash/exe close the
    next run resumes at phase_done+1 instead of starting from zero.
    """
    guard = tile_guard(total_tiles)
    phases = []
    for i in range(guard["phases_needed"]):
        start = i * PHASE_TILES
        phases.append({"phase": i + 1, "tiles_from": start + 1,
                       "tiles_to": min(start + PHASE_TILES, total_tiles),
                       "status": "done" if i < phase_done else "todo",
                       "checkpoint": f"tiles={total_tiles} phase_done={i + 1}/{guard['phases_needed']}"})
    return {"guard": guard, "phase_done": phase_done,
            "resume_phase": phase_done + 1 if phase_done < guard["phases_needed"] else None,
            "phases": phases,
            "log_line": f"FEDITOR-RENEW checkpoint tiles={total_tiles} level={guard['level']} "
                        f"phase_done={phase_done}/{guard['phases_needed']} phase_tiles={PHASE_TILES} "
                        f"corridor_buffer_m={CORRIDOR_BUFFER_M} resume=last_saved_phase"}

def write_checkpoint(path, total_tiles: int, phase_done: int = 0) -> dict:
    """Write crash checkpoint JSON; resume reads phase_done from it."""
    import json as _json
    from pathlib import Path as _Path
    doc = phase_plan(total_tiles, phase_done)
    _Path(path).write_text(_json.dumps(doc, ensure_ascii=False, indent=2), encoding="utf-8")
    return doc

def read_checkpoint(path) -> dict:
    import json as _json
    from pathlib import Path as _Path
    return _json.loads(_Path(path).read_text(encoding="utf-8"))

LAYERS = [
    ("roads", 'way["highway"]({bbox});', "spline roads, junctions, crossings"),
    ("buildings", 'way["building"]({bbox});relation["building"]({bbox});',
     "extruded footprints; height/levels tags else declared fallback"),
    ("stops", 'node["highway"="bus_stop"]({bbox});node["public_transport"="platform"]({bbox});',
     "bus stops matched to historical timetable stop names"),
    ("rail_water_landuse",
     'way["railway"]({bbox});way["natural"="water"]({bbox});way["landuse"]({bbox});way["leisure"="park"]({bbox});',
     "context: rail, rivers/sea, fields, parks"),
    ("amenities", 'node["amenity"]({bbox});way["amenity"]({bbox});',
     "schools, hospitals, stations as landmarks (labels only)"),
]

LICENCES = {
    "osm": "ODbL 1.0: attribution '© OpenStreetMap contributors'; "
           "derivative databases share-alike if publicly distributed",
    "aerial_regione_toscana": "Ortofoto Regione Toscana CC BY 4.0 where the "
                              "dataset metadata says so; attribute Regione Toscana, "
                              "check per-dataset licence before redistribution",
    "google_bing_aerial": "do not scrape/redistribute; reference viewing only "
                          "under their terms, never baked into a published map",
    "timetable_pdf": "originals not republished; extracted facts + source link",
}

def plan(lat: float, lon: float, radius_m: float = 1500) -> dict:
    dlat = radius_m / 111_320
    dlon = radius_m / (111_320 * max(math.cos(math.radians(lat)), 0.2))
    bbox = (lat - dlat, lon - dlon, lat + dlat, lon + dlon)  # S,W,N,E
    tiles_x = math.ceil(2 * radius_m / TILE_M)
    tiles_y = math.ceil(2 * radius_m / TILE_M)
    bbox_str = ",".join(f"{v:.6f}" for v in bbox)
    return {
        "centre": {"lat": lat, "lon": lon}, "radius_m": radius_m,
        "bbox_south_west_north_east": [round(v, 6) for v in bbox],
        "omsi_tiles": {"tile_m": TILE_M, "x": tiles_x, "y": tiles_y,
                       "total": tiles_x * tiles_y},
        "tile_guard": tile_guard(tiles_x * tiles_y),
        "phase_plan": phase_plan(tiles_x * tiles_y),
        "layers": [{"name": n, "overpass": q.format(bbox=bbox_str), "use": u}
                   for n, q, u in LAYERS],
        "building_height": "building:height / height / building:levels*3m; "
                           "missing = declared fallback by building type, "
                           "marked estimated, never presented as surveyed",
        "road_splines": "OSM highway class -> spline width/lanes; oneway, "
                        "maxspeed, surface, bridge/tunnel tags carried over; "
                        "junctions from shared nodes, crossings where footway meets road",
        "terrain": "DEM heightmap per tile if a licensed source is configured; "
                   "otherwise flat tiles declared as such",
        "aerial": "licensed ortofoto as editor reference + ground texture "
                  "only where licence allows redistribution",
        "licences": LICENCES,
        "honest_note": "Real geometry from OSM/aerial of today; historical "
                       "year applies to lines/timetables and to buildings "
                       "only where dated sources exist. A 2005 line on a "
                       "2026 street layout is labelled exactly that.",
    }

def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--lat", required=True, type=float)
    ap.add_argument("--lon", required=True, type=float)
    ap.add_argument("--radius-m", type=float, default=1500)
    a = ap.parse_args(argv)
    print(json.dumps(plan(a.lat, a.lon, a.radius_m), ensure_ascii=False, indent=2))
    return 0

if __name__ == "__main__":
    sys.exit(main())
