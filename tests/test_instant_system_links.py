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
    assert "Instant System (orari attuali)" in s
    assert "https://sim.97.prod.instant-system.com/it" in s
    assert "97 Autolinee Toscane (Instant System)" in s
    assert "https://sim.110.prod.instant-system.com/it" in s
    assert "110 Autoguidovie AGI Pavia (Instant System)" in s


def test_honest_limits():
    s = SRC.read_text(encoding="utf-8")
    assert "NON è una prova storica" in s
    assert "NON è un GTFS scaricabile automaticamente" in s
    assert "110 è la rete AGI di Pavia" in s
    assert "Nessun numero AGI Milano/linee Z verificato" in s


def test_doc_present():
    d = DOC.read_text(encoding="utf-8")
    assert "sim.97.prod.instant-system.com" in d
    assert "sim.110.prod.instant-system.com" in d
    assert "non" in d.lower() and "storica" in d.lower()
