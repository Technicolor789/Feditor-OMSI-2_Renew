"""Static checks: Instant System option in anno+città window.

97 = Autolinee Toscane (verified 2026-12-28 via Instant System
disclaimer_97 legal notes naming Autolinee Toscane S.p.A.).
110 = Autoguidovie AGI Pavia (link supplied/verified in chat).
Current timetables only: not historical proof, not automatic GTFS.
No invented AGI Milano / linee Z number.
"""
from pathlib import Path

SRC = Path(__file__).resolve().parents[1] / "src/ui/historical_create_window.cpp"
DOC = Path(__file__).resolve().parents[1] / "docs/instant-system-28-dicembre.md"


def test_links_and_labels():
    s = SRC.read_text(encoding="utf-8")
    assert "Fonti attuali (Instant System e siti ufficiali)" in s
    assert "https://sim.97.prod.instant-system.com/it" in s
    assert "97 Autolinee Toscane (Instant System)" in s
    assert "https://sim.110.prod.instant-system.com/it" in s
    assert "110 Autoguidovie AGI Pavia (Instant System)" in s


def test_honest_limits():
    s = SRC.read_text(encoding="utf-8")
    assert "NON è una prova storica" in s
    assert "NON è un GTFS scaricabile automaticamente" in s
    assert "110 è la rete AGI di Pavia" in s
    assert "Nessun numero Instant System verificato per AGI Milano/linee Z, STAR Mobility, AddaBus o Trenord" in s


def test_doc_present():
    d = DOC.read_text(encoding="utf-8")
    assert "sim.97.prod.instant-system.com" in d
    assert "sim.110.prod.instant-system.com" in d
    assert "non" in d.lower() and "storica" in d.lower()


def test_star_mobility_and_addabus_official_only():
    s = SRC.read_text(encoding="utf-8")
    assert "STAR Mobility orari (sito ufficiale)" in s
    assert "https://starmobility.it/orari-autobus/" in s
    assert "AddaBus (sito ufficiale)" in s
    assert "https://addabus.it/" in s
    # no invented Instant System number for them
    assert "STAR Mobility (Instant System)" not in s
    assert "AddaBus (Instant System)" not in s
    d = DOC.read_text(encoding="utf-8")
    assert "starmobility.it/orari-autobus" in d
    assert "addabus.it" in d


def test_autoguidovie_palina_pdf():
    s = SRC.read_text(encoding="utf-8")
    assert "Autoguidovie: PDF orari singola palina" in s
    assert "Codice palina Autoguidovie" in s
    assert "Apri PDF orari palina Autoguidovie" in s
    assert "PLT082" in s
    assert "https://tools.autoguidovie.it/OrariPaline/infoOrari.aspx?p=" in s
    # alphanumeric validation before URL build, no scraping
    assert "std::isalnum(c)" in s
    assert "autoguidovie_palina_url" in s
    assert "Orari attuali della palina: NON è una prova storica" in s
    assert "Nessuno scraping" in s
    d = DOC.read_text(encoding="utf-8")
    assert "tools.autoguidovie.it/OrariPaline/infoOrari.aspx?p=" in d
    assert "PLT082" in d


def test_trenord_official_only_no_invented_instant_number():
    s = SRC.read_text(encoding="utf-8")
    assert "Trenord orari (sito ufficiale)" in s
    assert "https://www.trenord.it/" in s
    assert "Trenord (Instant System)" not in s
    assert "Trenord (sito ufficiale + GTFS)" in s
    assert "dati.lombardia.it/download/3z4k-mxz9" in s
    d = DOC.read_text(encoding="utf-8")
    assert "nessun numero Instant System Trenord" in d
    assert "trenord.it" in d
    assert "Mia-Platform" in s
    assert "Mia-Platform" in d
    assert "mia-platform.eu/it/case-history/trenord" in d
    assert "nessun endpoint mia" in d.lower()

def test_trenord_station_details_endpoint_not_used():
    s = SRC.read_text(encoding="utf-8")
    assert "station-details" not in s
    assert "mirCode" not in s
    assert "S01492" not in s
    d = DOC.read_text(encoding="utf-8")
    assert "station-details?mirCode=S01492" in d
    assert "Milano Forlanini" in d
    assert "NON aggiunto a Feditor" in d
    assert "deep linking" in d
    assert "trenord.it/copyright" in d
