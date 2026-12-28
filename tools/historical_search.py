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
import unicodedata
from dataclasses import dataclass, field

# Registry of known operators per city: domains verified by hand.
# Extend from the community; keep provenance notes honest.
def _op(name, domains, note):
    return {"name": name, "domains": domains, "note": note}

# Toscana: current single operator from 2021-11-01 is Autolinee Toscane;
# historical years live under predecessor operators/consortia below.
# Domains are archive search targets, not proof a city/year line exists.
_AT = _op("Autolinee Toscane", ["at-bus.it"],
          "single Tuscany operator from 2021-11-01; current/recent years")
_CTT = _op("CTT Nord", ["cttnord.it", "lucca.cttnord.it", "pisa.cttnord.it",
                        "livorno.cttnord.it", "massa-carrara.cttnord.it"],
           "north Tuscany consortium until 2021-11-01")
_LAZZI = _op("Lazzi", ["lazzi.it", "lazzibus.it"],
             "historic operator; Wayback lazzi.it holds 2005 Viareggio PDFs")
_SITA = _op("SITA / sitabus", ["sitabus.it"],
            "hosts PDFs of several operators, not only historic SITA")

OPERATORS_BY_CITY: dict[str, list[dict]] = {
    "firenze": [_AT, _op("ATAF / ATAF&Li-nea", ["ataf.net"], "Florence urban until 2021"),
                _LAZZI, _SITA,
                _op("Autolinee Chianti Valdarno", ["acvbus.it"], "Chianti/Valdarno"),
                _op("Autolinee Mugello Valdisieve", ["amvbus.it"], "Mugello/Valdisieve")],
    "prato": [_AT, _op("CAP Autolinee", ["capautolinee.it"], "Prato until 2021"), _CTT, _LAZZI],
    "pistoia": [_AT, _op("BluBus / COPIT", ["blubus.it"], "Pistoia until 2021"), _CTT, _LAZZI],
    "pisa": [_AT, _CTT, _op("CPT Consorzio Pisano Trasporti", ["pisa.cttnord.it"], "Pisa until 2021"), _LAZZI],
    "livorno": [_AT, _CTT, _op("ATL Livorno", ["livorno.cttnord.it"], "Livorno/Elba until 2021")],
    "lucca": [_AT, _CTT, _op("Vaibus / CLAP", ["lucca.cttnord.it"], "Lucca/Versilia until 2021"), _LAZZI],
    "massa": [_AT, _CTT], "carrara": [_AT, _CTT],
    "siena": [_AT, _op("Siena Mobilità / Tiemme", ["sienamobilita.it", "tiemmespa.it"], "Siena/south Tuscany until 2021"), _SITA],
    "arezzo": [_AT, _op("Etruria Mobilità / Tiemme", ["etruriamobilita.it", "tiemmespa.it"], "Arezzo until 2021"), _LAZZI],
    "grosseto": [_AT, _op("Tiemme / RAMA", ["tiemmespa.it"], "Grosseto/Maremma until 2021")],
    "empoli": [_AT, _op("PiùBus", ["piubus.it"], "Empoli area until 2021"), _SITA],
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


def normalize_city(city: str) -> str:
    text = unicodedata.normalize("NFKD", city.strip().lower())
    return "".join(c for c in text if not unicodedata.combining(c))

def operators_for(city: str) -> list[dict]:
    return OPERATORS_BY_CITY.get(normalize_city(city), [])

TOSCANA_CITIES = ["Firenze", "Prato", "Pistoia", "Pisa", "Livorno", "Lucca",
                  "Viareggio", "Massa", "Carrara", "Siena", "Arezzo",
                  "Grosseto", "Empoli"]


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


def wayback_cdx_url(domain: str, year: int, pdf_only: bool = True,
                    city: str = "") -> str:
    """CDX URL: snapshot window year-1..year+2, optional city in original URL.

    A 2005 booklet may be snapshotted in 2006 (Lazzi Viareggio), so the
    snapshot year alone must not gate the search; the printed service
    period inside the document decides the traffic light.
    """
    params = [("url", f"{domain}/*"), ("from", str(year - 1)),
              ("to", str(year + 2)), ("output", "json"),
              ("collapse", "digest")]
    if pdf_only:
        params.append(("filter", "mimetype:application/pdf"))
    if city:
        params.append(("filter", f"original:.*(?i){city}.*"))
    return "https://web.archive.org/cdx/search/cdx?" + urllib.parse.urlencode(params)


def wayback_snapshot_url(timestamp: str, original_url: str) -> str:
    return f"https://web.archive.org/web/{timestamp}/{original_url}"


def fetch_wayback_pdfs(domain: str, year: int, timeout: float = 20.0, city: str = "") -> list[Source]:
    """Really query the CDX API. Gentle: caller rate-limits between domains."""
    url = wayback_cdx_url(domain, year, city=city)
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
        "wayback_cdx": {d: wayback_cdx_url(d, year, city=city) for d in domains},
        "progress": [f"Cerco operatori di {city}… trovati: " + (", ".join(o["name"] for o in ops) or "nessuno nel registro, uso query generiche"),
                     f"Cerco PDF orari {year} su Wayback e archivi operatori…",
                     "Leggo periodo stampato, linea e fermate…",
                     "Pronto: linee verdi/gialle da scegliere, rosse mai inventate."],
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
                found = fetch_wayback_pdfs(d, year, city=city)
            except Exception as exc:  # network/archive hiccup: report, don't fake
                result["sources"].append(
                    {"domain": d, "error": f"{type(exc).__name__}: {exc}"})
                continue
            seen = {x.get("url") for x in result["sources"]}
            for s in found:
                if s.url in seen:
                    continue
                seen.add(s.url)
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
