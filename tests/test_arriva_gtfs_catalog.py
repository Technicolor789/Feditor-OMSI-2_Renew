#!/usr/bin/env python3
"""Arriva: siti ufficiali + catalogo GTFS onesto, no Origami API."""
import pathlib, sys
ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import operator_registry as reg

def test_arriva_sites_and_catalog():
    ops = {o.id: o for o in reg.LOMBARDIA}
    assert ops["arriva-bergamo"].site == "https://bergamo.arriva.it/orari-e-percorsi/"
    assert ops["arriva-brescia"].site == "https://brescia.arriva.it/orari-e-percorsi/"
    assert ops["arriva-cremona"].site == "https://cremona.arriva.it/orari-e-percorsi/"
    for oid in ("arriva-bergamo", "arriva-brescia", "arriva-cremona"):
        assert ops[oid].catalog == "https://mobilitydatabase.org/feeds/gtfs/mdb-3746"
        assert ops[oid].gtfs == ""  # nessun GTFS ufficiale diretto inventato
        assert "Community" in ops[oid].notes
        assert "non spacciarlo per ufficiale" in ops[oid].notes

def test_no_origami_api_in_ui():
    ui = (ROOT / "src/ui/historical_create_window.cpp").read_text(encoding="utf-8")
    assert "mobilitydatabase.org/feeds/gtfs/mdb-3746" in ui
    assert "bergamo.arriva.it/orari-e-percorsi" in ui
    assert "brescia.arriva.it/orari-e-percorsi" in ui
    assert "arriva.origami.aesys.com" not in ui
    assert "getNextStopTransits" not in ui

def test_doc_honest():
    doc = (ROOT / "docs/operatori-regioni-28-dicembre.md").read_text(encoding="utf-8")
    assert "BusOne Community Feed" in doc
    assert "GTFS ufficiale diretto Arriva" in doc

if __name__ == "__main__":
    test_arriva_sites_and_catalog(); test_no_origami_api_in_ui(); test_doc_honest()
    print("3/3 OK")
