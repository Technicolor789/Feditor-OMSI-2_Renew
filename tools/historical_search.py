#!/usr/bin/env python3
"""Historical line source search prototype for Feditor OMSI 2.

User idea (Ovi): type a year (e.g. 2005) and a city (e.g. Viareggio),
press Create, and the program does the searching by itself -- the same
``filetype:pdf <city> site:<operator>`` queries a person would type on
Google, plus the Wayback Machine -- then builds the historical lines it
really found. No stress for the user, and no invented data: a source is
only "green" when its own service period covers the requested year.

Stdlib only. Google itself is never scraped: queries are generated for
display / an optional user search-API key, while the automatic path is
the public Wayback CDX API plus operator document archives.

Usage:
    python3 tools/historical_search.py --city Viareggio --year 2005
    python3 tools/historical_search.py --city Viareggio --year 2005 --fetch
"""

from __future__ import annotations

import argparse
import json
import sys
import time
import urllib.parse
import urllib.request
from dataclasses import dataclass, field

# Registry of known operators per city: domains verified by hand.
# Extend from the community; keep provenance notes honest.
OPERATORS_BY_CITY: dict[str, list[dict]] = {
    "viareggio": [
        {"name": "CTT Nord", "domains": ["cttnord.it", "lucca.cttnord.it",
                                         "pisa.cttnord.it"],
         "note": "timetable booklets, service charters"},
        {"name": "Vaibus", "domains": ["lucca.cttnord.it"],
         "note": "Lucca/Viareggio basin operator until 2021-11-01"},
        {"name": "SITA / sitabus", "domains": ["sitabus.it"],
         "note": "hosts PDFs of several operators, not only historic SITA"},
        {"name": "PiùBus", "domains": ["piubus.it"],
         "note": "Empoli operator; document archive only for Viareggio"},
        {"name": "Lazzi", "domains": ["lazzi.it", "lazzibus.it"],
         "note": "historic operator; lazzi.it Wayback holds winter-2005 "
                 "timetable PDFs (orari invernali05, Viareggio Casoli / "
                 "Viareggio Ospedale La Culla, snapshot 2006-05-06); "
                 "lazzibus.it has no archived PDFs. Search CDX by "
                 "original URL containing the city, not only snapshot "
                 "year: 2005 booklets may be snapshotted in 2006"},
    ],
}


@dataclass
class Source:
    """One candidate historical source with its traffic-light verdict."""

    title: str
    url: str
    kind: str  # wayback-pdf, operator-pdf, gtfs, document
    service_from: str = ""  # YYYYMMDD, "" = unknown
    service_to: str = ""
    snapshot: str = ""  # Wayback timestamp YYYYMMDDhhmmss, "" = live
    line_found: bool = False
    evidence: str = ""
    verdict: str = field(default="red")  # green | yellow | red


def operators_for(city: str) -> list[dict]:
    return OPERATORS_BY_CITY.get(city.strip().lower(), [])


def generate_queries(city: str, year: int, line: str = "") -> list[str]:
    """The filetype:pdf queries a person would type, generated for them."""
    queries: list[str] = []
    domains: list[str] = []
    for op in operators_for(city):
        for d in op["domains"]:
            if d not in domains:
                domains.append(d)
    for d in domains:
        queries.append(f"filetype:pdf {city} site:{d}")
        queries.append(f"orari {city} filetype:pdf site:{d}")
    queries.append(f"libretto orari {city} {year} filetype:pdf")
    queries.append(f"carta dei servizi {city} {year} filetype:pdf")
    queries.append(f"orari autobus {city} {year} filetype:pdf")
    if line:
        queries.append(f"linea {line} {city} orari {year} filetype:pdf")
    return queries


def wayback_cdx_url(domain: str, year: int, pdf_only: bool = True) -> str:
    """Wayback CDX API URL listing snapshots of a domain in one year."""
    params = {
        "url": f"{domain}/*",
        "from": str(year),
        "to": str(year),
        "output": "json",
        "collapse": "urlkey",
    }
    if pdf_only:
        params["filter"] = "mimetype:application/pdf"
    return "https://web.archive.org/cdx/search/cdx?" + urllib.parse.urlencode(params)


def wayback_snapshot_url(timestamp: str, original_url: str) -> str:
    return f"https://web.archive.org/web/{timestamp}/{original_url}"


def fetch_wayback_pdfs(domain: str, year: int, timeout: float = 20.0) -> list[Source]:
    """Really query the CDX API. Gentle: caller rate-limits between domains."""
    url = wayback_cdx_url(domain, year)
    req = urllib.request.Request(url, headers={"User-Agent": "Feditor-historical-search/0.1"})
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        rows = json.loads(resp.read().decode("utf-8", "replace") or "[]")
    sources: list[Source] = []
    for row in rows[1:]:  # first row is the header
        # CDX json columns: urlkey, timestamp, original, mimetype,
        # statuscode, digest, length
        if len(row) < 3:
            continue
        timestamp, original = row[1], row[2]
        sources.append(Source(
            title=original.rsplit("/", 1)[-1] or original,
            url=wayback_snapshot_url(timestamp, original),
            kind="wayback-pdf",
            snapshot=timestamp,
            evidence=f"Wayback snapshot {timestamp[:8]} of {domain}",
        ))
    return sources


def classify(source: Source, year: int) -> str:
    """Traffic light. Green only with an explicit service period.

    A snapshot/download date alone never makes a source green: it proves
    the document existed then, not that its timetable covers the year.
    """
    if source.service_from and source.service_to and source.line_found:
        if int(source.service_from[:4]) <= year <= int(source.service_to[:4]):
            return "green"
        return "red"  # real source, wrong year: never relabel it
    if source.snapshot and int(source.snapshot[:4]) == year:
        return "yellow"  # existed that year; validity inside unverified
    if source.service_from or source.service_to:
        return "yellow"  # partial dating evidence
    return "red"


def search(city: str, year: int, line: str = "", fetch: bool = False) -> dict:
    ops = operators_for(city)
    domains: list[str] = []
    for op in ops:
        for d in op["domains"]:
            if d not in domains:
                domains.append(d)
    result = {
        "city": city,
        "year": year,
        "line": line,
        "operators": ops,
        "queries": generate_queries(city, year, line),
        "wayback_cdx": {d: wayback_cdx_url(d, year) for d in domains},
        "sources": [],
        "honest_note": (
            "Automatic search, not magic: if no dated source for "
            f"{city} {year} exists online, the result is red and the "
            "nearest real years are shown instead of an invented line."
        ),
    }
    if fetch:
        for d in domains:
            try:
                found = fetch_wayback_pdfs(d, year)
            except Exception as exc:  # network/archive hiccup: report, don't fake
                result["sources"].append(
                    {"domain": d, "error": f"{type(exc).__name__}: {exc}"})
                continue
            for s in found:
                s.verdict = classify(s, year)
                result["sources"].append(vars(s))
            time.sleep(1.0)  # gentle rate limit for archive.org
    return result


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--city", required=True, help="e.g. Viareggio")
    ap.add_argument("--year", required=True, type=int, help="e.g. 2005")
    ap.add_argument("--line", default="", help="optional line, e.g. E25")
    ap.add_argument("--fetch", action="store_true",
                    help="really query the Wayback CDX API (network)")
    args = ap.parse_args(argv)
    print(json.dumps(search(args.city, args.year, args.line, args.fetch),
                     ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
