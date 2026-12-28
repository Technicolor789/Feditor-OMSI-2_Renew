#!/usr/bin/env python3
"""Extract line/period evidence from timetable PDF *text*.

Input is text already extracted from a PDF (e.g. `pdftotext -layout`),
never the original PDF: originals stay unpublished until licence is
clear. Conservative by design: the printed service period decides the
traffic light; filename/metadata years are only candidates (yellow);
unreadable fields stay empty instead of being invented.

Usage:
    pdftotext -layout libretto.pdf - | python3 tools/timetable_extract.py --year 2005
    python3 tools/timetable_extract.py --year 2021 --text-file libretto.txt
"""
from __future__ import annotations
import argparse, json, re, sys

MONTHS = {m: i + 1 for i, m in enumerate(
    ["gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno",
     "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"])}
OPERATORS = ["CTT Nord", "Vaibus", "CLAP", "Lazzi", "ATAF", "CAP Autolinee",
             "BluBus", "COPIT", "CPT", "ATL", "Tiemme", "Siena Mobilità",
             "Etruria Mobilità", "PiùBus", "Autolinee Toscane", "SITA", "CLUB"]

def _d(day, month, year): return f"{int(year):04d}{int(month):02d}{int(day):02d}"

def parse_printed_period(text: str) -> dict:
    """Service period printed inside the document, exactly as printed."""
    t = " ".join(text.split())
    m = re.search(r"(?:in vigore|valid[oi]|valido)\s+dal\s+(\d{1,2})[/.\-](\d{1,2})[/.\-](\d{4})\s+al\s+(\d{1,2})[/.\-](\d{1,2})[/.\-](\d{4})", t, re.I)
    if m:
        a, b = _d(m[1], m[2], m[3]), _d(m[4], m[5], m[6])
        return {"service_from": a, "service_to": b, "printed": m.group(0),
                "anomaly": "end date before start date as printed; not corrected" if b < a else ""}
    m = re.search(r"dal\s+(\d{1,2})\s+(" + "|".join(MONTHS) + r")\s+(\d{4})\s+al\s+(\d{1,2})\s+(" + "|".join(MONTHS) + r")\s+(\d{4})", t, re.I)
    if m:
        a = _d(m[1], MONTHS[m[2].lower()], m[3]); b = _d(m[4], MONTHS[m[5].lower()], m[6])
        return {"service_from": a, "service_to": b, "printed": m.group(0),
                "anomaly": "end date before start date as printed; not corrected" if b < a else ""}
    return {"service_from": "", "service_to": "", "printed": "", "anomaly": ""}

def extract(text: str, year: int, filename: str = "") -> dict:
    period = parse_printed_period(text)
    line_m = re.search(r"AUTOLINEA\s+([A-ZÀ-Ù0-9 .'\-]+?)(?:\s+in vigore|\s+Orari|\n|$)", text, re.I)
    code_m = re.search(r"\b(?:linea\s+)?([A-Z]{0,2}\d{1,3}[A-Z]?)\b(?=[^\n]{0,40}(?:orari|feriale|festivo))", text, re.I)
    operator = next((o for o in OPERATORS if re.search(r"\b" + re.escape(o) + r"\b", text, re.I)), "")
    stops = []
    for raw in text.splitlines():
        line = raw.strip(" |")
        m = re.match(r"^([A-ZÀ-Ù][A-Za-zÀ-ù .'\-]{2,45}?)\s+\d{1,2}[.:]\d{2}\b", line)
        if m and m.group(1).strip() not in stops:
            stops.append(m.group(1).strip())
    line_found = bool(line_m or code_m) and bool(stops)
    verdict = "red"
    if period["service_from"] and line_found:
        start_y, end_y = int(period["service_from"][:4]), int(period["service_to"][:4])
        if start_y <= year <= end_y or (period["anomaly"] and start_y == year):
            verdict = "green"
        elif abs(start_y - year) <= 1:
            verdict = "yellow"  # nearby real year, never relabelled
    elif line_found and re.search(rf"(?<!\d){year}(?!\d)", filename + " " + text[:2000]):
        verdict = "yellow"  # year in title/filename only: candidate
    return {"line": (line_m.group(1).strip(" -") if line_m else (code_m.group(1) if code_m else "")),
            "operator_printed": operator, "stops": stops, "line_found": line_found,
            **period, "verdict": verdict,
            "evidence": period["printed"] or "no printed service period found"}

def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--year", required=True, type=int)
    ap.add_argument("--text-file", default="-", help="extracted PDF text, - = stdin")
    ap.add_argument("--filename", default="", help="original PDF filename (candidate evidence only)")
    a = ap.parse_args(argv)
    text = sys.stdin.read() if a.text_file == "-" else open(a.text_file, encoding="utf-8", errors="replace").read()
    print(json.dumps(extract(text, a.year, a.filename), ensure_ascii=False, indent=2))
    return 0

if __name__ == "__main__":
    sys.exit(main())
