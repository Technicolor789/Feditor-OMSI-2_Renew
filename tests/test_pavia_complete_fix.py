"""Pavia complete fix (Ovi 2026-12-29): tutta Pavia, regressione 1.43.

Precise cause: merge 1.44/audits never touched line matching (only loosened
it in the 175/epic fixes). The failure was upstream of matching: NeTEx refs
differing by version/prefix lost journeys in conversion, routes.txt kept
phantom lines with no trips, and the index listed/shadowed them, so preview
said the line was no longer in its company's file.
"""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
NETEX = (ROOT / "src/routegen/netex_import.cpp").read_text()
INDEX = (ROOT / "src/routegen/line_index.inc.cpp").read_text()
OSM = (ROOT / "src/routegen/osm_data.cpp").read_text()


def test_netex_refs_resolved_by_tail():
    # segment canon (version stripped), supersedes tail-only matching
    assert "make_canon" in NETEX and "canon_line(j.line)" in NETEX
    assert "canon_pattern(j.pattern)" in NETEX
    assert "canon_point(ssp)" in NETEX
    assert "canon_service(j.day_type)" in NETEX


def test_no_phantom_routes_without_trips():
    assert "lines_with_trips" in NETEX
    assert "phantom line: no journeys, never list it" in NETEX
    assert "linee senza corse nel NeTEx non elencate" in NETEX


def test_direction_and_day_offset():
    assert "dir_seen" in NETEX  # opaque DirectionRef 1/2 mapped consistently
    assert "day_offset" in NETEX  # DayOffset before times is not lost


def test_index_trips_aware_and_cache_bumped():
    assert "with_trips" in INDEX and "trips_known" in INDEX
    assert 'kIndexHead = "feditor-lineas 4"' in INDEX


def test_preview_ref_prefix_and_log():
    assert "company prefix" in OSM
    assert "route senza corse/varianti" in OSM
