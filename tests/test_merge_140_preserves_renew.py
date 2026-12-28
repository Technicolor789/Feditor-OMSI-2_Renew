"""Static checks: upstream 1.40 merged, Renew features preserved."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(path):
    return (ROOT / path).read_text(encoding="utf-8", errors="ignore")


def test_version_140():
    assert '"1.40"' in read("include/omsi/editor_version.hpp")
    assert '"1.40"' in read("include/omsi/updater.hpp")


def test_upstream_140_pieces_present():
    assert (ROOT / "src/editor/street_walk.cpp").exists()
    assert (ROOT / "src/routegen/ai_source.cpp").exists()
    assert (ROOT / "src/routegen/signs.cpp").exists()
    assert (ROOT / "ffi/omsi_vehicle_ffi/src/car_people.rs").exists()
    assert "street_walk.cpp" in read("CMakeLists.txt")
    assert "FelixAyram" in read("NOTICE.md")


def test_depot_tool_with_renew_guard():
    src = read("src/ui/route_preview_window.cpp")
    assert "s.tool == 3" in src  # 1.40 depot by hand
    assert "eff_ok(h.street, h.seg)" in src  # Renew anti-crash guard
    assert "h.seg + 1 < st.nodes.size()" in src
    assert "<<<<<<<" not in src


def test_renew_sources_and_bays_preserved():
    hist = read("src/ui/historical_create_window.cpp")
    assert "sim.97.prod.instant-system.com" in hist
    assert "sim.110.prod.instant-system.com" in hist
    assert "STAR Mobility" in hist and "AddaBus" in hist
    assert "kFarBay = 90" in read("src/routegen/match_shape.cpp")
    assert "bus_station" in read("src/routegen/route_preview.cpp")
    assert "tile_guard" in read("src/ui/route_preview_window.cpp")
    assert "historical_create_window.cpp" in read("CMakeLists.txt")


def test_merge_doc_present():
    doc = read("docs/feditor-140-merge-28-dicembre.md")
    assert "v1.40" in doc and "FelixAyram" in doc
