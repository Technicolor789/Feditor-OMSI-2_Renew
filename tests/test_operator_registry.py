"""Registro operatori per regione: Lombardia completa, z509 STAR."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import json
import operator_registry as opreg
SRC = (ROOT / "src/ui/historical_create_window.cpp").read_text(encoding="utf-8")


def test_lombardia_complete():
    names = " ".join(o.name for o in opreg.operators_for_region("Lombardia"))
    for must in ("STAR Mobility", "Autoguidovie AGI Milano", "Autoguidovie AGI Pavia",
                 "AddaBus", "ATM", "Trenord", "NET", "ASF", "Arriva", "SAL",
                 "STAV", "Linee Lecco", "SAB", "Bergamo", "Brescia", "APAM"):
        assert must in names, must
    assert len(opreg.operators_for_region("Lombardia")) >= 20


def test_z509_is_star_mobility():
    hits = opreg.find_line("z509")
    assert hits and hits[0].id == "star-mobility"
    assert "z509 = STAR Mobility" in SRC
    assert "Motta Visconti - Milano Famagosta M2" in SRC


def test_no_invented_endpoints():
    for op in opreg.LOMBARDIA + opreg.TOSCANA + opreg.VENETO:
        for url in (op.site, op.gtfs, op.catalog):
            assert not url or url.startswith("https://"), (op.id, url)
    # nessun Instant System inventato per STAR/AddaBus/AGI Milano
    assert "STAR Mobility (Instant System)" not in SRC
    assert "AddaBus (Instant System)" not in SRC
    agi = next(o for o in opreg.LOMBARDIA if o.id == "autoguidovie-milano")
    assert "instant-system" not in agi.site
    trenord = next(o for o in opreg.LOMBARDIA if o.id == "trenord")
    assert trenord.site == "https://www.trenord.it/"
    assert "instant-system" not in trenord.site
    assert "dati.lombardia.it" in trenord.gtfs
    assert "Nessun numero Instant System Trenord verificato" in trenord.notes
    assert "Trenord (Instant System)" not in SRC


def test_region_ui():
    assert "Operatori per regione" in SRC
    assert 'ImGui::Combo("Regione"' in SRC
    assert "Sito ufficiale" in SRC and "GTFS/Catalogo" in SRC
    assert "https://agenziatpl.it/open-data/gtfs" in SRC
    assert "nessun endpoint inventato" in SRC


def test_doc_limits():
    d = (ROOT / "docs/operatori-regioni-28-dicembre.md").read_text(encoding="utf-8")
    assert "z509" in d and "STAR Mobility" in d
    assert "NON sono una prova storica" in d


def test_z509_dataset_extracted_not_republished():
    d = json.loads((ROOT / "tools/z509_star_dataset.json").read_text(encoding="utf-8"))
    assert d["line"] == "z509" and d["operator"] == "STAR Mobility"
    assert d["service"]["valid_from"] == "2026-09-14"
    assert d["service"]["andata_courses"] == 38
    assert d["service"]["ritorno_courses"] == 36
    assert "Milano Famagosta (M2 Area Interscambio)" in d["main_stops_andata"]
    assert all(not s.get("republished", False) for s in d["sources"])
    assert opreg.LINE_DATASETS["z509"]["dataset"] == "tools/z509_star_dataset.json"
    assert "Fermate principali: Trivolzio-Paese" in SRC
    assert "AllTransUA route 14450: fonte candidata da verificare" in SRC


def test_arriva_bergamo_origami_swagger_not_used():
    op = next(o for o in opreg.LOMBARDIA if o.id == "arriva-bergamo")
    assert "arriva.origami.aesys.com/swagger" in op.notes
    assert "getNextStopTransitsBERGAMO" in op.notes
    assert "NON usato" in op.notes
    assert "origami.aesys.com" not in op.site
    assert "origami.aesys.com" not in op.gtfs
    assert "origami.aesys.com" not in SRC
    d = (ROOT / "docs/operatori-regioni-28-dicembre.md").read_text(encoding="utf-8")
    assert "getNextStopTransitsBERGAMO" in d and "NON usato" in d


def test_lombardia_ui_shows_all_21_numbered_scrollable():
    for must in ("STAR Mobility", "Autoguidovie AGI Milano", "Autoguidovie AGI Pavia",
                 "AddaBus", "Trenord", "Arriva Bergamo", "Arriva Brescia",
                 "Arriva Cremona", "ASF Autolinee", "APAM Mantova", "Linee Lecco",
                 "ATM Milano", "Air Pullman", "Movibus", "NET Nord Est", "STAV",
                 "STIE", "FORTI", "Bergamo Trasporti", "Brescia Trasporti",
                 "SAL Autoservizi"):
        assert must in SRC, must
    assert "operatori caricati (scorri la lista" in SRC
    assert "ImVec2(0.f, 320.f)" in SRC
    assert "ImGuiWindowFlags_AlwaysVerticalScrollbar" in SRC
    assert '"%d/%d %s - %s"' in SRC
    assert len(opreg.operators_for_region("Lombardia")) == 21
