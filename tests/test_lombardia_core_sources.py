"""Lista GTFS core Lombardia: operatori mancanti (Ovi 2026-12-29).

La lista zone core (ATM/AirPullman/Movibus/NET/STAV/Lombardy) viene da
country_files (Mobility Database + Transitous), non dalla finestra
storica. Trenord GTFS ufficiale va in kOwn; gli altri senza GTFS
ufficiale diretto hanno pannello fonti nella stessa UI core.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OSM = (ROOT / "src/routegen/osm_data.cpp").read_text()
IDX = (ROOT / "src/routegen/line_index.inc.cpp").read_text()
UI = (ROOT / "src/ui/route_import_window.cpp").read_text()
REG = (ROOT / "tools/operator_registry.py").read_text()
DOC = (ROOT / "docs/operatori-regioni-28-dicembre.md").read_text()


def test_trenord_official_gtfs_in_core_kown():
    assert '"lombardia-trenord", "Trenord", "Lombardia"' in OSM
    assert "https://www.dati.lombardia.it/download/3z4k-mxz9/application%2Fzip" in OSM
    assert "CC BY 4.0 - Regione Lombardia / Trenord" in OSM


def test_country_files_adds_own_and_dedupes_transitous():
    assert "own verified feeds belong in the core finder too" in IDX
    assert "lower(name).find(lower(o.provider))" in IDX
    assert "already added above from kOwn" in IDX


def test_core_ui_lombardia_sources_panel():
    assert "draw_lombardia_sources" in UI
    for name in ("STAR Mobility", "AGI Milano", "AddaBus", "Trenord",
                 "Arriva Bergamo", "ASF Autolinee", "APAM", "Linee Lecco"):
        assert name in UI, name
    for url in ("https://starmobility.it/orari-autobus/",
                "https://agenziatpl.it/open-data/gtfs",
                "https://addabus.it/",
                "https://mobilitydatabase.org/feeds/gtfs/mdb-3746",
                "https://mobilitydatabase.org/feeds/gtfs/mdb-3749",
                "https://www.apam.it/it/orari-completi-linee",
                "https://www.leccotrasporti.it/"):
        assert url in UI, url
    assert "Nessun GTFS ufficiale diretto inventato" in UI
    assert "origami" not in UI.lower()


def test_registry_and_doc_aligned():
    assert "ASF_GTFS_CATALOG" in REG and "mdb-3749" in REG
    assert "NeTEx via NAP" in REG
    assert "Lista GTFS core Lombardia" in DOC
    assert "nessun feed inventato" in DOC

def test_lombardia_operators_in_zone_dropdown_itself():
    for zone in ("Lombardia STAR Mobility", "Lombardia AGI Autoguidovie",
                 "Lombardia AddaBus", "Lombardia Trenord", "Lombardia Arriva",
                 "Lombardia ASF", "Lombardia APAM", "Lombardia Linee Lecco"):
        assert zone in IDX, zone
    assert "kLombardiaSourceZones" in IDX
    assert "fonti PDF/catalogo" in UI
    assert "draw_lombardia_zone_panel(s.zone)" in UI
    assert "Nessun GTFS ufficiale diretto inventato" in UI
