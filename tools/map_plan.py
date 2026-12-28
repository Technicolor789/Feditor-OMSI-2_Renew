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
