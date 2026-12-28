"""dati.gov.it catalogo nazionale GTFS: scoperta, non fonte AGI."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import gtfs_sources as gtfs
import operator_registry as opreg

SRC = (ROOT / "src/ui/historical_create_window.cpp").read_text(encoding="utf-8")
DOC = (ROOT / "docs/operatori-regioni-28-dicembre.md").read_text(encoding="utf-8")
URL = "https://www.dati.gov.it/node/192?tags=gtfs"


def test_dati_gov_it_is_national_catalog_not_feed():
    src = next(s for s in gtfs.SOURCES if s.id == "dati-gov-it-gtfs")
    assert src.kind == "catalog"  # mai scaricato come zip operatore
    assert src.url == URL
    assert "catalogo nazionale" in src.name
    # esempi visti davvero sulla pagina tag GTFS il 2026-12-29
    for seen in ("Lecce", "Milano AMAT", "Trenord"):
        assert seen in src.notes
    # AGI non risulta su dati.gov.it: detto chiaro, non inventato
    assert "Nessun dataset Autoguidovie/AGI trovato" in src.notes
    assert "non e' la fonte AGI" in src.notes
    # il catalogo compare anche cercando una citta' lombarda
    assert src in gtfs.sources_for("pioltello")


def test_agi_notes_and_ui_honest():
    agi = next(o for o in opreg.LOMBARDIA if o.id == "autoguidovie-milano")
    assert "nessun dataset Autoguidovie/AGI trovato" in agi.notes
    assert opreg.DATI_GOV_IT_GTFS == URL
    assert "Catalogo nazionale dati.gov.it GTFS" in SRC
    assert URL in SRC
    assert "nessun dataset Autoguidovie/AGI" in SRC
    assert "dati.gov.it NON è la fonte AGI" in DOC
    # nessun proxy terzi spacciato per fonte ufficiale AGI
    assert "proxy.busone" not in SRC
    assert all("proxy.busone" not in s.url for s in gtfs.SOURCES)
