"""Registro operatori per regione: Lombardia completa, z509 STAR."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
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
    for op in opreg.LOMBARDIA + opreg.TOSCANA:
        for url in (op.site, op.gtfs, op.catalog):
            assert not url or url.startswith("https://"), (op.id, url)
    # nessun Instant System inventato per STAR/AddaBus/AGI Milano
    assert "STAR Mobility (Instant System)" not in SRC
    assert "AddaBus (Instant System)" not in SRC
    agi = next(o for o in opreg.LOMBARDIA if o.id == "autoguidovie-milano")
    assert "instant-system" not in agi.site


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
