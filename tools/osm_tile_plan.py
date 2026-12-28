#!/usr/bin/env python3
"""Download/cache OSM (Overpass) and assign features to 300 m OMSI tiles.

Real place geometry (roads, buildings/structures, bus stops, rail/water)
comes from OpenStreetMap today; the historical year applies to lines and
timetables. Output is a tile plan/summary, not a finished OMSI map:
spline/building generation in the editor is the next step.

Licence: OSM data © OpenStreetMap contributors, ODbL 1.0. Raw cache stays
local (not committed); summaries carry attribution. Derivative databases
distributed publicly are share-alike under ODbL.
"""
from __future__ import annotations
import argparse, hashlib, json, math, os, sys, urllib.parse, urllib.request
from collections import Counter, defaultdict

TILE_M = 300
OVERPASS = "https://overpass-api.de/api/interpreter"

def bbox(lat, lon, radius_m):
    dlat = radius_m / 111_320
    dlon = radius_m / (111_320 * max(math.cos(math.radians(lat)), 0.2))
    return (lat - dlat, lon - dlon, lat + dlat, lon + dlon)

def overpass_query(bb):
    s, w, n, e = (f"{v:.6f}" for v in bb)
    b = f"{s},{w},{n},{e}"
    return f"""[out:json][timeout:60];
(
  way["highway"]({b});
  way["building"]({b});
  node["highway"="bus_stop"]({b});
  node["public_transport"="platform"]({b});
  way["railway"]({b});
  way["natural"="water"]({b});
  way["leisure"="park"]({b});
  node["amenity"]({b});
);
out center tags;"""

def fetch(lat, lon, radius_m, cache_dir):
    q = overpass_query(bbox(lat, lon, radius_m))
    key = hashlib.sha256(q.encode()).hexdigest()[:16]
    os.makedirs(cache_dir, exist_ok=True)
    path = os.path.join(cache_dir, f"overpass-{key}.json")
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            return json.load(f), path, True
    req = urllib.request.Request(
        OVERPASS, data=urllib.parse.urlencode({"data": q}).encode(),
        headers={"User-Agent": "Feditor-OMSI2-Renew/0.1 (historical map prototype)"})
    with urllib.request.urlopen(req, timeout=90) as r:
        data = json.loads(r.read().decode("utf-8", "replace"))
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f)
    return data, path, False

def classify(tags):
    if tags.get("highway") == "bus_stop" or tags.get("public_transport") == "platform":
        return "stops"
    if "building" in tags:
        return "buildings"
    if "highway" in tags:
        return "roads"
    if "railway" in tags:
        return "rail"
    if tags.get("natural") == "water":
        return "water"
    if tags.get("leisure") == "park":
        return "parks"
    if "amenity" in tags:
        return "amenities"
    return "other"

def tile_plan(data, lat, lon, radius_m, city="", year=None):
    tiles = defaultdict(Counter)
    totals, road_classes, stop_names = Counter(), Counter(), []
    for el in data.get("elements", []):
        tags = el.get("tags", {}) or {}
        c = el.get("center") or el
        if "lat" not in c or "lon" not in c:
            continue
        # local metres from centre, then 300 m OMSI tile indices
        x = (c["lon"] - lon) * 111_320 * math.cos(math.radians(lat))
        y = (c["lat"] - lat) * 111_320
        if abs(x) > radius_m or abs(y) > radius_m:
            continue
        kind = classify(tags)
        totals[kind] += 1
        tiles[(math.floor(x / TILE_M), math.floor(y / TILE_M))][kind] += 1
        if kind == "roads":
            road_classes[tags.get("highway", "?")] += 1
        if kind == "stops" and tags.get("name") and len(stop_names) < 40:
            stop_names.append(tags["name"])
    side = math.ceil(2 * radius_m / TILE_M)
    return {
        "city": city, "historical_year": year,
        "centre": {"lat": lat, "lon": lon}, "radius_m": radius_m,
        "bbox_south_west_north_east": [round(v, 6) for v in bbox(lat, lon, radius_m)],
        "omsi_tiles": {"tile_m": TILE_M, "grid": f"{side}x{side}",
                       "total_grid": side * side, "with_features": len(tiles)},
        "feature_totals": dict(totals),
        "road_classes": dict(road_classes.most_common()),
        "sample_stop_names_today": stop_names,
        "tiles": [{"x": x, "y": y, **dict(c)} for (x, y), c in sorted(tiles.items())],
        "attribution": "© OpenStreetMap contributors",
        "licence": "ODbL 1.0; derivative databases share-alike if publicly distributed",
        "honest_note": "OSM geometry is today; historical year applies to "
                       "lines/timetables. Tile plan only: editor spline/"
                       "building generation not done yet.",
    }

def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--city", default="Viareggio")
    ap.add_argument("--year", type=int, default=2005)
    ap.add_argument("--lat", type=float, required=True)
    ap.add_argument("--lon", type=float, required=True)
    ap.add_argument("--radius-m", type=float, default=900)
    ap.add_argument("--cache-dir", default=".cache/osm")
    ap.add_argument("--out", default="")
    a = ap.parse_args(argv)
    data, cache, hit = fetch(a.lat, a.lon, a.radius_m, a.cache_dir)
    plan = tile_plan(data, a.lat, a.lon, a.radius_m, a.city, a.year)
    plan["cache"] = {"file": cache, "hit": hit, "raw_committed": False}
    text = json.dumps(plan, ensure_ascii=False, indent=2)
    if a.out:
        with open(a.out, "w", encoding="utf-8") as f:
            f.write(text + "\n")
    print(text)
    return 0

if __name__ == "__main__":
    sys.exit(main())
