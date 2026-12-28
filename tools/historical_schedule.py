#!/usr/bin/env python3
"""Export proven historical timetable facts as a map sidecar.

Reads docs/historical-lines-viareggio-2005.json (extracted facts + source
links; original PDFs are not republished) and writes JSON + stops CSV that
can sit beside a generated OMSI map. Stop matching to OSM is by normalised
name only and is labelled as a candidate, never as proof of position.
"""
from __future__ import annotations
import argparse, csv, json, re, sys, unicodedata
from pathlib import Path

def normalize_stop(name: str) -> str:
    text = unicodedata.normalize("NFKD", name.lower())
    text = "".join(c for c in text if not unicodedata.combining(c))
    text = re.sub(r"\(.*?\)", "", text)
    text = text.replace("p.za", "piazza").replace("staz.", "stazione")
    return re.sub(r"[^a-z0-9]+", " ", text).strip()

def sidecar(data: dict) -> dict:
    lines = []
    for src in data.get("sources", []):
        if src.get("verdict") != "green":
            continue
        lines.append({
            "name": src["line"], "operator": data.get("operator"),
            "year": data.get("year"), "verdict": "green",
            "service_printed_evidence": src.get("evidence"),
            "source_url": src.get("url"), "example_times": src.get("example"),
            "stops": [{"order": i + 1, "name": s,
                       "osm_match_key": normalize_stop(s),
                       "note": "candidate name match to OSM stop; position from OSM today"}
                      for i, s in enumerate(src.get("stops", []))],
        })
    return {"city": data.get("city"), "year": data.get("year"),
            "honest_note": "Geometry OSM today; timetable facts proven for the year. Original PDFs not republished.",
            "licence_note": data.get("license_note"), "lines": lines,
            "tile_guard": {"safe": 400, "warn": 900, "block": 1600,
                           "phase": 100, "corridor_buffer_m": 600}}

def write_sidecar(data: dict, out_json: Path, out_csv: Path) -> dict:
    doc = sidecar(data)
    out_json.write_text(json.dumps(doc, ensure_ascii=False, indent=2), encoding="utf-8")
    with out_csv.open("w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh)
        w.writerow(["line", "stop_order", "stop", "osm_match_key", "year", "source_url"])
        for line in doc["lines"]:
            for stop in line["stops"]:
                w.writerow([line["name"], stop["order"], stop["name"],
                            stop["osm_match_key"], doc["year"], line["source_url"]])
    return doc

def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--input", default="docs/historical-lines-viareggio-2005.json")
    ap.add_argument("--out-json", default="feditor_historical_viareggio_2005.json")
    ap.add_argument("--out-csv", default="feditor_historical_viareggio_2005_stops.csv")
    a = ap.parse_args(argv)
    data = json.loads(Path(a.input).read_text(encoding="utf-8"))
    doc = write_sidecar(data, Path(a.out_json), Path(a.out_csv))
    print(json.dumps({"lines": len(doc["lines"]),
                      "stops": sum(len(x["stops"]) for x in doc["lines"]),
                      "out_json": a.out_json, "out_csv": a.out_csv}, ensure_ascii=False))
    return 0

if __name__ == "__main__":
    sys.exit(main())
