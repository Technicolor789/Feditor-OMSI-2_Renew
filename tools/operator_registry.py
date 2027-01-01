#!/usr/bin/env python3
"""Registro operatori per regione (Feditor Renew).

Regola Ovi 2026-12-28: prima scegli la regione, poi il programma carica
gli operatori di quella regione. Solo siti ufficiali o cataloghi
verificati: nessun endpoint inventato, nessun numero Instant System
inventato. Campo vuoto = fonte non ancora verificata, non si indovina.
Orari attuali != prova storica: per un anno passato servono PDF datati
o feed archiviati con periodo provato.
"""
from __future__ import annotations
import argparse, json
from dataclasses import dataclass, asdict

AGENZIA_TPL_GTFS = "https://agenziatpl.it/open-data/gtfs"  # CC BY 4.0, bacino Milano/Monza/Lodi/Pavia
DATI_GOV_IT_GTFS = "https://www.dati.gov.it/node/192?tags=gtfs"  # catalogo nazionale, scoperta dataset GTFS
ARRIVA_GTFS_CATALOG = "https://mobilitydatabase.org/feeds/gtfs/mdb-3746"
ASF_GTFS_CATALOG = "https://mobilitydatabase.org/feeds/gtfs/mdb-3749"  # Mobility Database: ASF Autolinee BusOne Community Feed (non ufficiale operatore)  # Mobility Database: feed Arriva Italia BusOne, Community Feed (non ufficiale operatore)
ARRIVA_GTFS_NOTE = "GTFS Arriva Italia: nessun download ufficiale operatore/Agenzia TPL/dati.gov.it verificato (controllo 2026-12-29; Agenzia TPL copre bacino Milano/Monza/Lodi/Pavia, non Bergamo/Brescia/Cremona). Catalogo Mobility Database mdb-3746 elenca feed BusOne Community, rielaborato, periodo 2026-08-28/2027-06-08: usarlo solo con attribuzione BusOne e fonte originale, non spacciarlo per ufficiale Arriva. Nessuna API Origami/Aesys usata."

@dataclass
class Operator:
    id: str; name: str; region: str; area: str
    site: str = ""        # sito ufficiale orari (verificato)
    gtfs: str = ""        # download GTFS diretto ufficiale (verificato)
    catalog: str = ""     # pagina catalogo ufficiale che elenca il feed
    lines_hint: str = ""  # esempi linea noti, per la ricerca linea
    pdf_complete: str = ""  # pagina ufficiale PDF orari completi/linee (verificata)
    pdf_stop: str = ""      # pagina/tool ufficiale PDF singola palina/fermata (verificata)
    notes: str = ""

LOMBARDIA = [
 Operator("star-mobility", "STAR Mobility", "Lombardia",
   "Milano sud-ovest, Lodi, Pavia", site="https://starmobility.it/orari-autobus/",
   catalog=AGENZIA_TPL_GTFS, lines_hint="z509 Motta Visconti-Milano Famagosta M2",
   notes="z509 è STAR Mobility (PDF ufficiali starmobility.it, dal 14/09/2026). Dataset estratto: tools/z509_star_dataset.json. GTFS area Milano nel catalogo Agenzia TPL; orari anche NeTEx via NAP nazionale/Regione Lombardia. Nessun numero Instant System verificato. Se non compare nella lista GTFS core, pannello fonti Lombardia in route_import_window.cpp."),
 Operator("autoguidovie-milano", "Autoguidovie AGI Milano Sud-Est", "Lombardia",
   "Milano sud-est (linee Z)", site="https://milanosudest.autoguidovie.it/it/orario-milano-sudest-scolastico2425",
   catalog=AGENZIA_TPL_GTFS, lines_hint="z401 z405 z407",
   notes="GTFS Agenzia TPL: dati non ancora disponibili (2026-12-10). Controllo dati.gov.it 2026-12-29: nessun dataset Autoguidovie/AGI trovato nel catalogo nazionale GTFS, quindi dati.gov.it non e' la fonte AGI. Nessun numero Instant System verificato per Milano/Z."),
 Operator("autoguidovie-pavia", "Autoguidovie AGI Pavia", "Lombardia",
   "Pavia", site="https://sim.110.prod.instant-system.com/it",
   catalog=AGENZIA_TPL_GTFS, notes="Instant System 110 = rete AGI Pavia. GTFS Agenzia TPL non ancora disponibile."),
 Operator("addabus", "AddaBus", "Lombardia", "Lodi / Adda",
   site="https://addabus.it/", notes="Nessun numero Instant System verificato: sito ufficiale. Orari NeTEx via NAP nazionale/Regione Lombardia, nessun GTFS ufficiale diretto verificato."),
 Operator("atm-milano", "ATM Milano", "Lombardia", "Milano urbano",
   catalog=AGENZIA_TPL_GTFS,
   notes="GTFS ATM via Agenzia Mobilità Ambiente e Territorio Comune di Milano, linkato dal catalogo Agenzia TPL."),
 Operator("trenord", "Trenord", "Lombardia", "Ferrovie regionali Lombardia",
   site="https://www.trenord.it/",
   gtfs="https://www.dati.lombardia.it/download/3z4k-mxz9/application%2Fzip",
   lines_hint="S/R/RE/Malpensa Express",
   notes="Nessun numero Instant System Trenord verificato (ricerche 2026-12-28: site:instant-system.com e site:instant-system.com/disclaimers senza risultati; app ufficiale Trenord su piattaforma digitale Mia-Platform, partner tecnologico Trenord, non Instant System; fonte: https://www.mia-platform.eu/it/case-history/trenord-la-piattaforma-digitale-della-mobilita-in-lombardia). Nessun endpoint MIA pubblico inventato. Non inventare numero: sito ufficiale trenord.it + GTFS ufficiale dati.lombardia.it, CC-BY-4.0."),
 Operator("net", "NET Nord Est Trasporti", "Lombardia", "Milano nord-est, Monza e Brianza",
   site="https://www.nordesttrasporti.it/", catalog=AGENZIA_TPL_GTFS,
   notes="GTFS Monza e Brianza nel catalogo Agenzia TPL."),
 Operator("air-pullman", "Air Pullman (CAL)", "Lombardia", "Milano nord-ovest",
   catalog=AGENZIA_TPL_GTFS, notes="GTFS area Milano nel catalogo Agenzia TPL. Sito da verificare: non inventato."),
 Operator("movibus", "Movibus", "Lombardia", "Milano ovest (linee Z6xx)",
   site="https://movibus.it/orari-autobus/", catalog=AGENZIA_TPL_GTFS, lines_hint="Z601 Z602 Z620",
   notes="GTFS area Milano nel catalogo Agenzia TPL."),
 Operator("stav", "STAV Autolinee", "Lombardia", "Milano sud-ovest, Vigevano (linee z55x)",
   site="https://stavautolinee.it/orari-corse/", catalog=AGENZIA_TPL_GTFS, lines_hint="z551 z553 z560",
   notes="GTFS area Milano nel catalogo Agenzia TPL."),
 Operator("stie", "STIE", "Lombardia", "Milano ovest, Varese", catalog=AGENZIA_TPL_GTFS,
   notes="Segnalato da Ovi 2027-01-01: NeTEx CCISS Asset 132021 verificato, urbano/extraurbano Varese-Milano, profilo italiano livello 1 gz:xml, bottone leggi-dentro zona Lombardia STIE. GTFS Agenzia TPL non ancora disponibile."),
 Operator("forti-lodi", "FORTI Autoservizi", "Lombardia", "Lodi",
   catalog=AGENZIA_TPL_GTFS, notes="GTFS Agenzia TPL area Lodi: non ancora disponibile."),
 Operator("asf-autolinee", "ASF Autolinee", "Lombardia", "Como, Lecco",
   site="https://www.asfautolinee.it/", lines_hint="C110 C130 C140",
   catalog=ASF_GTFS_CATALOG, notes="Orari PDF ufficiali sul sito. GTFS diretto ufficiale non verificato: catalogo Mobility Database mdb-3749 = BusOne Community Feed, rielaborato, non ufficiale ASF. Pannello fonti anche nella ricerca linee core (route_import_window.cpp, More options)."),
 Operator("arriva-bergamo", "Arriva Italia Bergamo (ex SAL/SAB)", "Lombardia",
   "Bergamo, Lecco", site="https://bergamo.arriva.it/orari-e-percorsi/",
   catalog=ARRIVA_GTFS_CATALOG,
   notes="Orari ufficiali Bergamo/Lecco sul sito Arriva. " + ARRIVA_GTFS_NOTE + " Swagger Origami/Aesys segnalato da Ovi https://arriva.origami.aesys.com/swagger/index.html con GET /api/Transits/getNextStopTransitsBERGAMO (stopId/platform/from/to/maxTransits): pagina raggiungibile ma nessun termine/documentazione pubblica per terzi trovato (controllo 2026-12-29), sembra integrazione dispositivi come Dolomiti Bus, quindi NON usato in Feditor, nessuna chiamata automatica/scraping."),
 Operator("arriva-brescia", "Arriva Italia Brescia", "Lombardia", "Brescia",
   site="https://brescia.arriva.it/orari-e-percorsi/", catalog=ARRIVA_GTFS_CATALOG,
   notes="Orari ufficiali Brescia sul sito Arriva. " + ARRIVA_GTFS_NOTE),
 Operator("arriva-cremona", "Arriva Italia Cremona", "Lombardia", "Cremona",
   site="https://cremona.arriva.it/orari-e-percorsi/", catalog=ARRIVA_GTFS_CATALOG,
   notes="Orari ufficiali Cremona sul sito Arriva. " + ARRIVA_GTFS_NOTE),
 Operator("atb-bergamo", "Bergamo Trasporti / ATB Bergamo", "Lombardia",
   "Bergamo urbano", site="https://www.atb.bergamo.it/", lines_hint="1 3 5 e-BRT funicolari",
   notes="Audit Ovi 2026-12-29: mancava da dropdown/pannello core, ora zona Lombardia ATB Bergamo. NeTEx CCISS Asset 131309 verificato 2027-01-01 nel Dataset 5486 (ATB urbano Bergamo, profilo italiano livello 1, gz:xml), bottone leggi-dentro; nessun GTFS ufficiale diretto verificato. PDF orari linee ufficiali atb.bergamo.it/trasporti-pubblici/linee (rettangolo PDF)."),
 Operator("sai-treviglio", "SAI Treviglio", "Lombardia",
   "Cassano d'Adda urbano",
   notes="Segnalato da Ovi 2027-01-01: NeTEx CCISS Asset 310444 verificato, azienda SAI Treviglio servizio urbano Cassano d'Adda, profilo italiano livello 1 gz:xml, bottone leggi-dentro zona Lombardia SAI Treviglio; nessun GTFS ufficiale diretto verificato."),
 Operator("teb-bergamo", "TEB Tramvie Elettriche Bergamasche", "Lombardia",
   "Tram T1 Bergamo-Albino (T2 in arrivo)", site="https://www.teb.bergamo.it/it/il-mio-viaggio/fermate-e-orari", lines_hint="T1 Bergamo-Albino",
   notes="Audit Ovi 2026-12-29: mancava del tutto dal registro, ora zona Lombardia TEB Tram Bergamo. NeTEx dentro CCISS Dataset 5486 (TEB); fermate/orari ufficiali teb.bergamo.it."),
 Operator("brescia-mobilita", "Brescia Trasporti / Brescia Mobilità", "Lombardia",
   "Brescia urbano e metro", site="https://www.bresciamobilita.it/",
   notes="Audit Ovi 2026-12-29: mancava da dropdown/pannello core, ora zona Lombardia Brescia Trasporti. NeTEx CCISS Asset 132312 verificato 2026-12-29 (profilo italiano livello 1, gz:xml, urbano Brescia + metro), bottone leggi-dentro."),
 Operator("apam-mantova", "APAM Mantova", "Lombardia", "Mantova urbano e interurbano",
   site="https://www.apam.it/it/orari-completi-linee", notes="PDF orari completi ufficiali; orari NeTEx via NAP nazionale, nessun GTFS ufficiale diretto verificato."),
 Operator("linee-lecco", "Linee Lecco / Lecco Trasporti", "Lombardia", "Lecco",
   site="https://www.leccotrasporti.it/", notes="Sito ufficiale Lecco Trasporti/Linee Lecco; orari NeTEx via NAP nazionale, nessun GTFS ufficiale diretto verificato."),
 Operator("sal", "SAL Autoservizi (ora Arriva)", "Lombardia", "Bergamo-Lecco",
   site="https://www.sal-autoservizi.it/", notes="Verificare confluenza Arriva prima dell'uso storico."),
]

# PDF orari Lombardia (idea Ovi 2026-12-29): completi per linea + singola
# palina/fermata dove esiste davvero. Solo pagine ufficiali verificate;
# vuoto = non verificato, non si inventa. PDF attuali != prova storica.
PDF_SOURCES_LOMBARDIA = {
 "star-mobility": ("https://starmobility.it/orari-autobus/", ""),
 "autoguidovie-milano": ("https://milanosudest.autoguidovie.it/it/orario-milano-sudest-scolastico2425",
   "https://tools.autoguidovie.it/agiwebtools/realtimeMobile.aspx?lotto=SE"),
 "autoguidovie-pavia": ("https://sim.110.prod.instant-system.com/it", ""),
 "addabus": ("https://addabus.it/", ""),
 "atm-milano": ("", ""),  # PDF fermata orari.atm.it verificati (es. 925), nessuna pagina indice verificata
 "trenord": ("https://www.trenord.it/en/routes-and-timetables/",
             "https://www.trenord.it/en/routes-and-timetables/"),
 "net": ("https://www.nordesttrasporti.it/", ""),
 "movibus": ("https://movibus.it/orari-autobus/", ""),
 "stav": ("https://stavautolinee.it/orari-corse/", ""),
 "asf-autolinee": ("https://www.asfautolinee.it/", ""),
 "arriva-bergamo": ("https://bergamo.arriva.it/orari-e-percorsi/", ""),
 "arriva-brescia": ("https://brescia.arriva.it/orari-e-percorsi/", ""),
 "arriva-cremona": ("https://cremona.arriva.it/orari-e-percorsi/", ""),
 "atb-bergamo": ("https://www.atb.bergamo.it/trasporti-pubblici/linee", ""),
 "teb-bergamo": ("https://www.teb.bergamo.it/it/il-mio-viaggio/fermate-e-orari", ""),
 "stie": ("https://stie.it/", ""),
 "forti-lodi": ("https://www.autoserviziforti.com/index.php/it/servizi/autolinee/orari", ""),
 "brescia-mobilita": ("https://www.bresciamobilita.it/", ""),
 "apam-mantova": ("https://www.apam.it/it/orari-completi-linee", ""),
 "linee-lecco": ("https://www.leccotrasporti.it/", ""),
 "sal": ("https://www.sal-autoservizi.it/", ""),
}
for _op in LOMBARDIA:
    if _op.id in PDF_SOURCES_LOMBARDIA:
        _op.pdf_complete, _op.pdf_stop = PDF_SOURCES_LOMBARDIA[_op.id]

TOSCANA = [
 Operator("autolinee-toscane", "Autolinee Toscane", "Toscana", "Regionale Toscana",
   site="https://sim.97.prod.instant-system.com/it",
   gtfs="https://regionetoscana.smartregion.toscana.it/mobility/artifacts/gtfs",
   notes="Instant System 97. GTFS regionale CC-BY-4.0 (vedi gtfs_sources.py)."),
]

VENETO = [
 Operator("dolomiti-bus", "Dolomiti Bus", "Veneto",
   "Provincia di Belluno, Cortina d'Ampezzo, Feltre",
   site="https://dolomitibus.it/it/l/orario-dolomiti/index",
   lines_hint="Belluno Feltre Cortina Cadore Skibus",
   notes="Orari ufficiali dolomitibus.it (unico riferimento consigliato dall'azienda). Piattaforma Origami/Aesys segnalata da Ovi: https://dolomitibus.origami.aesys.com/ si presenta come microservizio API REST che rende disponibile GTFS da feed pubblico ai dispositivi Dolomitibus: e' integrazione dispositivi, non un download GTFS pubblico documentato per terzi, quindi NON usato come GTFS in Feditor. Feed BusOne/Mobility Database = community, non ufficiale: escluso. GTFS diretto ufficiale non verificato (controllo 2026-12-29)."),
]

REGIONS = {"Lombardia": LOMBARDIA, "Toscana": TOSCANA, "Veneto": VENETO}

# Dataset linee estratti da PDF ufficiali forniti da Ovi: solo dati
# estratti con fonti/periodo, PDF originali NON ripubblicati nel repo.
LINE_DATASETS = {
    "z509": {
        "operator_id": "star-mobility",
        "dataset": "tools/z509_star_dataset.json",
        "valid_from": "2026-09-14",
        "main_stops": ["Trivolzio-Paese", "Bereguardo", "Motta Visconti",
                       "Casorate Primo", "Vernate", "Noviglio Santa Corinna",
                       "Binasco Autostazione", "Milano Famagosta M2"],
        "sources": [
            "https://starmobility.it/star/pdfmaior.php?line=z509&p=1",
            "https://starmobility.it/orari-autobus/",
        ],
        "candidate_sources_unverified": [
            "https://www.alltransua.com/database/route/14450",
        ],
    },
}
# Altre regioni: registro da popolare con fonti verificate; nel frattempo
# si usano il catalogo nazionale dati.gov.it (DATI_GOV_IT_GTFS, scoperta
# dataset ufficiali per regione) e Mobility Database (gtfs_sources.py catalog).

def operators_for_region(region: str) -> list[Operator]:
    for name, ops in REGIONS.items():
        if name.lower() == region.strip().lower():
            return ops
    return []

def find_line(line: str) -> list[Operator]:
    q = line.strip().lower()
    return [op for ops in REGIONS.values() for op in ops
            if q and q in op.lines_hint.lower()]

def main(argv=None):
    ap = argparse.ArgumentParser(description="Operatori per regione Feditor Renew")
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("list"); p.add_argument("--region", default="Lombardia")
    p = sub.add_parser("line"); p.add_argument("line")
    sub.add_parser("regions")
    a = ap.parse_args(argv)
    if a.cmd == "regions":
        print(json.dumps(sorted(REGIONS), ensure_ascii=False))
    elif a.cmd == "list":
        print(json.dumps([asdict(o) for o in operators_for_region(a.region)],
                         indent=1, ensure_ascii=False))
    else:
        print(json.dumps([asdict(o) for o in find_line(a.line)],
                         indent=1, ensure_ascii=False))
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
