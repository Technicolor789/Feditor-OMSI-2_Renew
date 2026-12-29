"""Fix problemi (Ovi 2026-12-29 sera): NeTEx Pavia, anteprima, crash, UX.

Found by audit after the Pavia complete fix:
- NeTEx canon compared the VERSION segment for versioned ids
  (IT:AGI:Line:175:1 -> tail "1") against the local id of unversioned refs,
  so versioned Pavia ids could still vanish; it was also quadratic.
- Nested Quay inside StopPlace forgot the parent on close.
- Truncated/multi-member gzip was silently half-read.
- Invalid times/coords/DayOffset flowed into the converted GTFS.
- Preview cache never refreshed; PDF sidecar was written during preview
  (before the user's OK) with unescaped JSON; preview duplicated under the
  zone panel; URL fields silently truncated long links.
"""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
NETEX = (ROOT / "src/routegen/netex_import.cpp").read_text()
OSM = (ROOT / "src/routegen/osm_data.cpp").read_text()
HDR = (ROOT / "src/routegen/osm_data.hpp").read_text()
UI = (ROOT / "src/ui/route_import_window.cpp").read_text()
INDEX = (ROOT / "src/routegen/line_index.inc.cpp").read_text()


def test_netex_canon_by_segments_not_version_tail():
    assert "make_canon" in NETEX and "id_keys" in NETEX
    assert "seg.pop_back(); // version" in NETEX
    assert "canon_line(j.line)" in NETEX and "canon_stop(ssp)" in NETEX
    assert "point_ssp_tail" not in NETEX  # ambiguous tail first-wins is gone


def test_netex_nested_objects_and_xml():
    assert "place_stack" in NETEX and "stop_stack" in NETEX
    assert "<![CDATA[" in NETEX and "<!--" in NETEX
    assert "decode_entities" in NETEX and "&#" in NETEX  # numeric entities


def test_netex_gzip_and_values_validated():
    assert "MZ_STREAM_END" in NETEX and "troncato" in NETEX
    assert "day_offset_seconds" in NETEX and "coord_of" in NETEX
    assert "h > 48" in NETEX  # 99:99 is not a time
    assert "stops_without_xy" in NETEX


def test_preview_cache_refresh_and_pdf_sidecar_on_ok():
    assert "std::chrono::hours(24)" in OSM  # cache refresh, stale fallback
    assert "write_pdf_sidecar" in OSM and "json_escape" in OSM
    assert "import_pdf_sidecar" in HDR and "pdf_imported" in HDR
    assert "rg::import_pdf_sidecar(pv, err)" in UI
    # preview must not write the sidecar before the OK
    assert "sidecar .txt + .json next to the cached PDF: this is the PDF import" not in OSM


def test_ui_no_duplicate_preview_no_truncated_url():
    assert "cciss_zone_preview" not in UI
    assert "char gtfs_url[4096]" in UI and "Link troppo lungo" in UI
    assert "BeginDisabled(s.gtfs_url_job.valid())" in UI


def test_index_and_zip_guards():
    assert "64ull << 20" in INDEX  # trips.txt cap: phantom lines stay out
    assert "flat(e.l.ref)" in INDEX  # tabs in names cannot corrupt cache
    assert "zip-bomb guard" in OSM
    assert "172 && b >= 16" in OSM  # correct 172.16/12 private range
