"""PDF orari Lombardia: completi + palina, solo ufficiali verificati."""
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import operator_registry as opreg
SRC = (ROOT / "src/ui/historical_create_window.cpp").read_text(encoding="utf-8")

def test_pdf_fields_official_only():
    for op in opreg.LOMBARDIA:
        for url in (op.pdf_complete, op.pdf_stop):
            assert not url or url.startswith("https://"), (op.id, url)
            assert "origami.aesys.com" not in url
    agi = next(o for o in opreg.LOMBARDIA if o.id == "autoguidovie-milano")
    assert "milanosudest.autoguidovie.it" in agi.pdf_complete
    assert "tools.autoguidovie.it" in agi.pdf_stop and "lotto=SE" in agi.pdf_stop
    star = next(o for o in opreg.LOMBARDIA if o.id == "star-mobility")
    assert star.pdf_complete == "https://starmobility.it/orari-autobus/"
    for oid in ("arriva-bergamo","arriva-brescia","arriva-cremona","asf-autolinee",
                "apam-mantova","linee-lecco","atb-bergamo","trenord"):
        op = next(o for o in opreg.LOMBARDIA if o.id == oid)
        assert op.pdf_complete.startswith("https://"), oid
    atm = next(o for o in opreg.LOMBARDIA if o.id == "atm-milano")
    assert atm.pdf_complete == "" and atm.pdf_stop == ""  # indice non verificato

def test_pdf_ui_buttons():
    assert "PDF orari completi" in SRC
    assert "PDF palina/fermata" in SRC
    assert "pdf_complete" in SRC and "pdf_stop" in SRC
    d = (ROOT / "docs/operatori-regioni-28-dicembre.md").read_text(encoding="utf-8")
    assert "PDF orari Lombardia: completi + palina" in d
    assert "NON sono una prova storica" in d
