"""Dolomiti Bus Veneto: orari ufficiali, Origami non GTFS pubblico."""
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import operator_registry as opreg
SRC = (ROOT / "src/ui/historical_create_window.cpp").read_text(encoding="utf-8")
DOC = (ROOT / "docs/operatori-regioni-28-dicembre.md").read_text(encoding="utf-8")

def test_veneto_dolomiti_bus_official_timetable():
    ops = opreg.operators_for_region("Veneto")
    assert [o.id for o in ops] == ["dolomiti-bus"]
    op = ops[0]
    assert op.site == "https://dolomitibus.it/it/l/orario-dolomiti/index"
    assert op.gtfs == "" and op.catalog == ""
    assert "Origami/Aesys" in op.notes
    assert "NON usato come GTFS" in op.notes
    assert "BusOne" in op.notes and "community" in op.notes

def test_ui_veneto_button_no_origami_gtfs():
    assert '"Veneto"' in SRC
    assert "Dolomiti Bus (orari ufficiali)" in SRC
    assert "Dolomiti Bus orari (sito ufficiale)" in SRC
    assert "https://dolomitibus.it/it/l/orario-dolomiti/index" in SRC
    assert "origami.aesys.com" in SRC  # solo nota onesta
    assert "proxy.busone.app" not in SRC
    assert "Dolomiti Bus" in DOC and "Origami/Aesys" in DOC
