#!/usr/bin/env python3
"""GTFS via internet for Feditor Renew (anno + città, senza stress).

Rules (same honesty as the historical PDF search):
- A current GTFS feed is current data. Typing 2005 never relabels it 2005.
- Green only when the feed's own service period (feed_info.txt, else
  calendar.txt/calendar_dates.txt span) includes the wanted year.
- Historical use needs an archived feed version whose period proves the year
  (Mobility Database / Transitland archives); the archive fetch date alone
  is yellow, never green.
- No scraping behind logins, no secret keys: only public direct URLs and
  public catalogues (Mobility Database feeds_v2.csv needs no key; its REST
  API needs a free token, so we do not use it. Transitland archive downloads
  may need an account/subscription, so we link the feed page instead).
- Licences travel with the data: catalogue metadata CC0/CC-BY, each feed
  keeps its publisher licence (shown, never assumed).
"""
from __future__ import annotations
import argparse, csv, hashlib, io, json, os, sys, time, urllib.request, zipfile
from dataclasses import dataclass, field, asdict
from datetime import date
from pathlib import Path

UA = "Feditor-Renew-GTFS/1.0 (personal map editor; contact via GitHub Technicolor789)"
MAX_ZIP_BYTES = 400 * 1024 * 1024  # Toscana regional feed is ~200 MB zipped
REQUIRED = ("agency.txt", "routes.txt", "stops.txt", "trips.txt", "stop_times.txt")

@dataclass
class Source:
    id: str; name: str; area: str; cities: list; url: str
    licence: str; attribution: str; kind: str = "operator"  # operator|catalog
    archive: str = ""   # archive page for historical versions, if any
    notes: str = ""

# Official / publisher URLs verified 2026-12-28. Direct download, no key.
SOURCES = [
 Source("at-toscana", "Autolinee Toscane (linee regionali Toscana)", "Toscana",
   ["viareggio","firenze","pisa","livorno","lucca","siena","arezzo","grosseto",
    "prato","pistoia","massa","carrara","empoli","camaiore","pietrasanta"],
   "https://regionetoscana.smartregion.toscana.it/mobility/artifacts/gtfs",
   "CC-BY-4.0 (dati.toscana.it)", "Regione Toscana — dati.toscana.it",
   archive="https://www.transit.land/data/feeds/f-s-lineeregionali",
   notes="Feed regionale unico, grande (~200 MB): scarica una volta, usa cache."),
 Source("gest-firenze", "GEST tramvia Firenze", "Toscana", ["firenze"],
   "https://dati.toscana.it/dataset/8bb8f8fe-fe7d-41d0-90dc-49f2456180d1/resource/1f62d551-65f4-49f8-9a99-e19b02077be3/download/gest.gtfs",
   "CC-BY-4.0 (dati.toscana.it)", "Regione Toscana — dati.toscana.it",
   archive="https://www.transit.land/data/feeds/f-s-gest"),
 Source("trenitalia-toscana", "Trenitalia (dataset Toscana)", "Italia/Toscana",
   ["viareggio","firenze","pisa","livorno","lucca","siena","arezzo","grosseto"],
   "https://dati.toscana.it/dataset/8bb8f8fe-fe7d-41d0-90dc-49f2456180d1/resource/4f85393b-357d-443d-8378-65de4198505f/download/trenitalia.gtfs",
   "CC-BY-4.0", "Regione Toscana — dati.toscana.it",
   archive="https://www.transit.land/data/feeds/f-sp-trenitaliaspa",
   notes="Archivio Transitland con versioni annuali: storico solo se periodo copre l'anno."),
 Source("trenord-lombardia", "Trenord Lombardia", "Lombardia", ["milano","pioltello"],
   "https://www.dati.lombardia.it/download/3z4k-mxz9/application%2Fzip",
   "CC-BY-4.0", "Regione Lombardia — dati.lombardia.it",
   archive="https://www.transit.land/data/feeds/f-u0n-trenord"),
 Source("atac-roma", "ATAC / Roma Mobilità", "Lazio", ["roma"],
   "https://romamobilita.it/sites/default/files/rome_static_gtfs.zip",
   "vedi pagina editore (Roma Mobilità)", "Roma Mobilità",
   archive="https://www.transit.land/data/feeds/f-sr-atac~romatpl~trenitalia"),
 Source("agenzia-tpl-lombardia", "Agenzia TPL GTFS bacino Milano/Monza/Lodi/Pavia",
   "Lombardia", ["milano","pioltello","monza","lodi","pavia"],
   "https://agenziatpl.it/open-data/gtfs",
   "CC BY 4.0 (pagina Agenzia TPL)", "Agenzia TPL", kind="catalog",
   notes="Feed disponibili: Air Pullman, ATM (via Comune Milano), Movibus, STAR Mobility, STAV, NET. Non ancora disponibili: Autoguidovie, STIE, FORTI, STAR Lodi. Pagina catalogo CC BY 4.0, ma i file stanno su usbshare.agenziatpl.it: KO/non disponibile verificato 2026-12-29 (segnalato da Ovi, fetch fallita). In Feditor il catalogo si legge dentro l'app e i link usbshare sono segnati [usbshare KO]; fallback: CCISS NeTEx STAR Asset 132349, Autoguidovie 686247, ATM 191301, AddaBus 2000147, NET 131272, GTFS ATM Comune ds929/AMAT."),
 Source("dati-gov-it-gtfs", "dati.gov.it catalogo nazionale GTFS",
   "Italia", [], "https://www.dati.gov.it/node/192?tags=gtfs",
   "vedi scheda dataset (licenza per dataset)", "dati.gov.it",
   kind="catalog",
   notes="Catalogo nazionale di scoperta, non un feed unico: verificato 2026-12-29, la pagina tag GTFS elenca per esempio TPL Lecce (Regione Puglia), GTFS Milano AMAT (Comune di Milano) e tabelle Orario Ferroviario Regionale Lombardia/Trenord (Regione Lombardia). Nessun dataset Autoguidovie/AGI trovato su dati.gov.it (ricerca site:dati.gov.it Autoguidovie GTFS senza risultati): non e' la fonte AGI, per AGI restano sito ufficiale, palina/Real Time e catalogo Agenzia TPL (feed non ancora disponibile). Link diretti dentro le schede dataset, nessun endpoint inventato."),
 Source("cciss-nap-lombardia-netex", "CCISS NAP nazionale Dataset 5486 Lombardia NeTEx",
   "Lombardia/Italia", [], "https://www.cciss.it/nap/mmtis/public/catalog/Dataset/5486",
   "licenza/termini per dataset sul portale NAP (non dichiarata CC nella scheda)",
   "CCISS / National Access Point italiano (Reg. UE 1926/2017)", kind="catalog",
   notes="Verificato 2026-12-29: NON e' GTFS. Dataset 5486 = TPL Regione Lombardia NeTEx profilo italiano livello 1, distribuzione gz:xml, 50 elementi/operatori (tra cui STAR Mobility, Autoguidovie, Arriva Italia, APAM, NET, Movibus, STIE, FORTI, ATM, Trenord, Trenitalia, Brescia Trasporti, ATB). Calendario, topologia/linee, orari, fermate. Catalogo pubblico senza login per la scheda; nessun endpoint download/API interno usato o inventato, lettore NeTEx in Feditor converte in GTFS interno con anteprima/import col OK; asset diretti STAR 132349, Autoguidovie 686247, ATM 191301, AddaBus 2000147, NET 131272 hanno bottoni leggi-dentro. NAP nazionale raccoglie anche altre regioni (dataset per regione/operatore)."),
 Source("atm-milano-gtfs", "ATM Milano GTFS (Comune di Milano ds929 / AMAT)",
   "Lombardia", ["milano","pioltello"],
   "https://dati.comune.milano.it/gtfs.zip",
   "vedi scheda dataset Comune di Milano ds929", "Comune di Milano / AMAT (dati ATM)",
   notes="Verificato 2026-12-29: GTFS generato da AMAT dai dati ATM, aggiornato ogni 2 settimane circa; scheda https://dati.comune.milano.it/dataset/ds929-orari-del-trasporto-pubblico-locale-nel-comune-di-milano-in-formato-gtfs e pagina AMAT https://www.amat-mi.it/it/servizi/pubblicazione-orari-trasporto-pubblico-locale-formato-gtfs/ danno lo stesso gtfs.zip diretto. In Feditor bottone leggi-dentro (anteprima/import in app)."),
 Source("cciss-star-netex", "STAR Mobility CCISS NeTEx Asset 132349",
   "Lombardia", ["milano","pioltello","lodi","pavia"],
   "https://www.cciss.it/nap/mmtis/public/catalog/Asset/132349",
   "licenza/termini per dataset sul portale NAP (non dichiarata CC nella scheda)",
   "CCISS / National Access Point italiano", kind="catalog",
   notes="Verificato 2026-12-29: NeTEx STAR Mobility profilo italiano livello 1, gz:xml (Lodi/Milano/Pavia). Scheda asset pubblica; in Feditor bottone leggi-dentro: scan scheda, risorsa NeTEx, conversione GTFS interno, import col OK."),
 Source("cciss-autoguidovie-netex", "Autoguidovie CCISS NeTEx Asset 686247",
   "Lombardia", ["milano","pioltello","monza","pavia","cremona","lodi"],
   "https://www.cciss.it/nap/mmtis/public/catalog/Asset/686247",
   "licenza/termini per dataset sul portale NAP (non dichiarata CC nella scheda)",
   "CCISS / National Access Point italiano", kind="catalog",
   notes="Verificato 2026-12-29: NeTEx Autoguidovie profilo italiano livello 1, gz:xml (Lodi/Milano/Monza Brianza/Pavia/Cremona). Fallback vero per AGI visto che Agenzia TPL non ha ancora il suo GTFS e usbshare e' KO. Bottone leggi-dentro in Feditor."),
 Source("cciss-atm-netex", "ATM Milano CCISS NeTEx Asset 191301",
   "Lombardia", ["milano"],
   "https://www.cciss.it/nap/mmtis/public/catalog/Asset/191301",
   "licenza/termini per dataset sul portale NAP (non dichiarata CC nella scheda)",
   "CCISS / National Access Point italiano", kind="catalog",
   notes="Verificato 2026-12-29: NeTEx ATM profilo italiano livello 1, gz:xml (Milano urbano). Alternativa al GTFS ATM Comune ds929/AMAT. Bottone leggi-dentro in Feditor."),
 Source("cciss-addabus-netex", "AddaBus CCISS NeTEx Asset 2000147",
   "Lombardia", ["lodi","milano"],
   "https://www.cciss.it/nap/mmtis/public/catalog/Asset/2000147",
   "licenza/termini per dataset sul portale NAP (non dichiarata CC nella scheda)",
   "CCISS / National Access Point italiano", kind="catalog",
   notes="Segnalato da Ovi e verificato 2026-12-29: NeTEx AddaBus profilo italiano livello 1, gz:xml, fermate/calendario/linee/orari. Scheda asset pubblica; in Feditor bottone leggi-dentro pannello Lombardia e zona AddaBus: scan scheda, risorsa NeTEx, conversione GTFS interno, import col OK."),
 Source("cciss-net-netex", "NET Trasporti CCISS NeTEx Asset 131272",
   "Lombardia", ["monza","milano"],
   "https://www.cciss.it/nap/mmtis/public/catalog/Asset/131272",
   "licenza/termini per dataset sul portale NAP (non dichiarata CC nella scheda)",
   "CCISS / National Access Point italiano", kind="catalog",
   notes="Segnalato da Ovi e verificato 2026-12-29: NeTEx Nord Est Trasporti (NET) profilo italiano livello 1, gz:xml, urbano/extraurbano provincia Monza Brianza, fermate/calendario/linee/orari. Scheda asset pubblica; in Feditor bottone leggi-dentro pannello Lombardia e zona NET: scan scheda, risorsa NeTEx, conversione GTFS interno, import col OK."),
 Source("cciss-brescia-netex", "Brescia Trasporti CCISS NeTEx Asset 132312",
   "Lombardia", ["brescia"],
   "https://www.cciss.it/nap/mmtis/public/catalog/Asset/132312",
   "licenza/termini per dataset sul portale NAP (non dichiarata CC nella scheda)",
   "CCISS / National Access Point italiano", kind="catalog",
   notes="Audit Ovi 2026-12-29 (mancava ATB Bergamo e non solo): verificato NeTEx Brescia Trasporti profilo italiano livello 1, gz:xml, urbano Brescia. Bottone leggi-dentro pannello Lombardia e zona Brescia Trasporti."),
 Source("cciss-atb-netex", "ATB Bergamo CCISS NeTEx Asset 131309",
   "Lombardia", ["bergamo"],
   "https://www.cciss.it/nap/mmtis/public/catalog/Asset/131309",
   "licenza/termini per dataset sul portale NAP (non dichiarata CC nella scheda)",
   "CCISS / National Access Point italiano", kind="catalog",
   notes="Segnalato da Ovi e verificato 2027-01-01 nel Dataset 5486: NeTEx ATB (Azienda Trasporti Bergamo) profilo italiano livello 1, gz:xml, urbano Bergamo. Bottone leggi-dentro pannello Lombardia e zona ATB Bergamo: scan scheda, risorsa NeTEx, conversione GTFS interno, import col OK."),
 Source("cciss-sai-treviglio-netex", "SAI Treviglio CCISS NeTEx Asset 310444",
   "Lombardia", ["treviglio","cassano d'adda"],
   "https://www.cciss.it/nap/mmtis/public/catalog/Asset/310444",
   "licenza/termini per dataset sul portale NAP (non dichiarata CC nella scheda)",
   "CCISS / National Access Point italiano", kind="catalog",
   notes="Segnalato da Ovi e verificato 2027-01-01: scheda CCISS dice dati NeTEx azienda SAI Treviglio, servizio pubblico di linea urbano comune di Cassano d'Adda, profilo italiano livello 1, gz:xml, fermate/calendario/linee/orari. Bottone leggi-dentro pannello Lombardia e zona SAI Treviglio: scan scheda, risorsa NeTEx, conversione GTFS interno, import col OK."),
 Source("cciss-stie-netex", "STIE CCISS NeTEx Asset 132021",
   "Lombardia", ["varese","milano ovest"],
   "https://www.cciss.it/nap/mmtis/public/catalog/Asset/132021",
   "licenza/termini per dataset sul portale NAP (non dichiarata CC nella scheda)",
   "CCISS / National Access Point italiano", kind="catalog",
   notes="Segnalato da Ovi e verificato 2027-01-01: scheda CCISS dice dati NeTEx azienda STIE, servizi pubblici di linea urbano ed extraurbano prevalentemente province Varese e Milano, profilo italiano livello 1, gz:xml, fermate/calendario/linee/orari. Bottone leggi-dentro pannello Lombardia e zona STIE: scan scheda, risorsa NeTEx, conversione GTFS interno, import col OK."),
 Source("mobility-database-catalog", "Mobility Database catalogo (feeds_v2.csv)",
   "Mondo/Italia", [], "https://files.mobilitydatabase.org/feeds_v2.csv",
   "metadati catalogo CC0; ogni feed: licenza editore", "MobilityData",
   kind="catalog",
   notes="CSV pubblico senza chiave. API REST richiede token gratuito: non usata."),
 Source("transitland-atlas", "Transitland Atlas (catalogo aperto)", "Mondo/Italia",
   [], "https://github.com/transitland/transitland-atlas",
   "catalogo CC-BY; ogni feed: licenza editore", "Transitland / Interline",
   kind="catalog",
   notes="Versioni archiviate: download può richiedere account; qui solo link pagina feed."),
]

def sources_for(city: str) -> list[Source]:
    c = city.strip().lower()
    hit = [s for s in SOURCES if s.kind == "operator" and c in s.cities]
    return hit + [s for s in SOURCES if s.kind == "catalog"]

# ---------- catalogue (Mobility Database CSV, no key) ----------
def parse_catalog_csv(text: str, country="IT", query="") -> list[dict]:
    out = []
    for row in csv.DictReader(io.StringIO(text)):
        if row.get("redirect.id"):  # superseded entry, not a live feed
            continue
        if (row.get("location.country_code") or "").upper() != country:
            continue
        if (row.get("data_type") or "gtfs").lower() not in ("gtfs", "gtfs_schedule", ""):
            continue
        if row.get("status") in ("inactive", "deprecated"):
            continue
        blob = " ".join(str(row.get(k, "")) for k in
                        ("provider", "name", "location.municipality",
                         "location.subdivision_name")).lower()
        if query and query.lower() not in blob:
            continue
        if row.get("authentication_type") not in (None, "", "0"):
            continue  # needs a key: skip, never embed secrets
        out.append({
            "id": row.get("id"), "provider": row.get("provider"),
            "name": row.get("name"), "municipality": row.get("location.municipality"),
            "subdivision": row.get("location.subdivision_name"),
            "url": row.get("urls.direct_download") or row.get("urls.latest"),
            "licence_url": row.get("urls.license") or "",
            "official": row.get("is_official")})
    out = [r for r in out if r["url"]]
    out.sort(key=lambda r: str(r.get("official")).lower() != "true")  # official first
    return out

# ---------- download + cache ----------
def cache_dir() -> Path:
    base = os.environ.get("FEDITOR_CACHE") or str(Path.home() / ".cache" / "feditor-renew")
    p = Path(base) / "gtfs"; p.mkdir(parents=True, exist_ok=True); return p

def download(url: str, dest: Path, max_age_h=24) -> dict:
    """Conditional GET (ETag/Last-Modified), size cap, sha256 sidecar."""
    meta_path = dest.with_suffix(dest.suffix + ".json")
    meta = json.loads(meta_path.read_text()) if meta_path.exists() else {}
    if dest.exists() and time.time() - dest.stat().st_mtime < max_age_h * 3600:
        return {**meta, "cached": True, "path": str(dest)}
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    if meta.get("etag"): req.add_header("If-None-Match", meta["etag"])
    if meta.get("last_modified"): req.add_header("If-Modified-Since", meta["last_modified"])
    try:
        with urllib.request.urlopen(req, timeout=120) as r:
            data = r.read(MAX_ZIP_BYTES + 1)
            if len(data) > MAX_ZIP_BYTES:
                raise ValueError(f"feed oltre {MAX_ZIP_BYTES//1024//1024} MB: fermato")
            tmp = dest.with_suffix(".part"); tmp.write_bytes(data); tmp.replace(dest)
            meta = {"url": url, "etag": r.headers.get("ETag"),
                    "last_modified": r.headers.get("Last-Modified"),
                    "sha256": hashlib.sha256(data).hexdigest(), "bytes": len(data),
                    "fetched_at": time.strftime("%Y-%m-%dT%H:%M:%S%z")}
    except urllib.error.HTTPError as e:
        if e.code == 304 and dest.exists():
            dest.touch(); return {**meta, "cached": True, "not_modified": True, "path": str(dest)}
        raise
    meta_path.write_text(json.dumps(meta, indent=1))
    return {**meta, "cached": False, "path": str(dest)}

# ---------- validation + service period ----------
def _rows(zf, name):
    try:
        raw = zf.read(name)
    except KeyError:
        return []
    return list(csv.DictReader(io.StringIO(raw.decode("utf-8-sig", "replace"))))

def _d(s):
    try: return date(int(s[:4]), int(s[4:6]), int(s[6:8]))
    except Exception: return None

def validate_gtfs(path: Path) -> dict:
    """Structural validation only (not the canonical validator)."""
    rep = {"path": str(path), "ok": False, "errors": [], "warnings": [],
           "counts": {}, "period": None, "period_source": None, "agencies": []}
    if not zipfile.is_zipfile(path):
        rep["errors"].append("non è uno zip GTFS"); return rep
    with zipfile.ZipFile(path) as zf:
        names = {n.split("/")[-1] for n in zf.namelist()}
        for req in REQUIRED:
            if req not in names: rep["errors"].append(f"manca {req}")
        if "calendar.txt" not in names and "calendar_dates.txt" not in names:
            rep["errors"].append("manca calendar.txt/calendar_dates.txt")
        if rep["errors"]: return rep
        for n in ("agency", "routes", "stops", "trips"):
            rep["counts"][n] = len(_rows(zf, f"{n}.txt"))
        rep["agencies"] = [r.get("agency_name") for r in _rows(zf, "agency.txt")]
        fi = _rows(zf, "feed_info.txt")
        if fi and _d(fi[0].get("feed_start_date", "")) and _d(fi[0].get("feed_end_date", "")):
            rep["period"] = [fi[0]["feed_start_date"], fi[0]["feed_end_date"]]
            rep["period_source"] = "feed_info.txt"
            rep["feed_version"] = fi[0].get("feed_version")
            rep["publisher"] = fi[0].get("feed_publisher_name")
        else:
            starts = [_d(r.get("start_date", "")) for r in _rows(zf, "calendar.txt")]
            ends = [_d(r.get("end_date", "")) for r in _rows(zf, "calendar.txt")]
            starts = [d for d in starts if d]; ends = [d for d in ends if d]
            if starts and ends:
                rep["period"] = [min(starts).strftime("%Y%m%d"), max(ends).strftime("%Y%m%d")]
                rep["period_source"] = "calendar.txt"
            else:
                rep["warnings"].append("periodo servizio non leggibile")
        if rep["counts"].get("routes", 0) == 0: rep["errors"].append("0 linee")
        if rep["counts"].get("stops", 0) == 0: rep["errors"].append("0 fermate")
    rep["ok"] = not rep["errors"]
    return rep

def classify_year(report: dict, year: int, archived=False) -> dict:
    """Green/yellow/red for anno+città. Current feed != historical."""
    if not report.get("ok"):
        return {"light": "rosso", "why": "feed non valido: " + "; ".join(report["errors"])}
    if not report.get("period"):
        return {"light": "giallo", "why": "periodo non leggibile nel feed: anno non provato"}
    a, b = _d(report["period"][0]), _d(report["period"][1])
    if a.year <= year <= b.year:
        return {"light": "verde",
                "why": f"periodo servizio {a}..{b} ({report['period_source']}) copre {year}"
                       + (" — versione archiviata" if archived else "")}
    return {"light": "rosso",
            "why": f"feed {a}..{b}: NON è {year}, mai rietichettato. "
                   f"Per {year} serve versione archiviata con periodo che lo copre, o PDF datato."}

def main(argv=None):
    ap = argparse.ArgumentParser(description="GTFS internet per Feditor Renew")
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("list"); p.add_argument("--city", default="")
    p = sub.add_parser("catalog"); p.add_argument("--query", default=""); p.add_argument("--country", default="IT")
    p = sub.add_parser("get"); p.add_argument("source_id"); p.add_argument("--year", type=int)
    p = sub.add_parser("validate"); p.add_argument("zip"); p.add_argument("--year", type=int)
    p.add_argument("--archived", action="store_true")
    a = ap.parse_args(argv)
    if a.cmd == "list":
        print(json.dumps([asdict(s) for s in sources_for(a.city)], indent=1, ensure_ascii=False))
    elif a.cmd == "catalog":
        src = next(s for s in SOURCES if s.id == "mobility-database-catalog")
        dest = cache_dir() / "feeds_v2.csv"
        print(download(src.url, dest), file=sys.stderr)
        print(json.dumps(parse_catalog_csv(dest.read_text("utf-8", "replace"),
                                           a.country, a.query), indent=1, ensure_ascii=False))
    elif a.cmd == "get":
        s = next((x for x in SOURCES if x.id == a.source_id), None)
        if not s or s.kind != "operator": sys.exit(f"sorgente sconosciuta: {a.source_id}")
        dest = cache_dir() / f"{s.id}.zip"
        info = download(s.url, dest); rep = validate_gtfs(dest)
        out = {"source": asdict(s), "download": info, "validation": rep}
        if a.year: out["year_check"] = classify_year(rep, a.year)
        print(json.dumps(out, indent=1, ensure_ascii=False))
    elif a.cmd == "validate":
        rep = validate_gtfs(Path(a.zip)); out = {"validation": rep}
        if a.year: out["year_check"] = classify_year(rep, a.year, a.archived)
        print(json.dumps(out, indent=1, ensure_ascii=False))
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
