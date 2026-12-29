"""Merge Feditor 1.43 in Renew: Renew features preserved, updater/counter off by default."""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent


def read(rel):
    return (ROOT / rel).read_text(encoding="utf-8", errors="ignore")


def test_version_143():
    assert '"1.43"' in read("include/omsi/editor_version.hpp")
    assert 'kNewsVersion = "1.43"' in read("include/omsi/updater.hpp")


def test_updater_and_counter_off_by_default_in_renew():
    cpp = read("src/app/updater.cpp")
    assert 'renew_opt_in("FEDITOR_RENEW_UPDATE_CHECK")' in cpp
    assert 'renew_opt_in("FEDITOR_RENEW_COUNT")' in cpp
    # news window still reachable without network
    assert cpp.index("look_for_news();") < cpp.index('renew_opt_in("FEDITOR_RENEW_UPDATE_CHECK")')


def test_renew_features_preserved():
    assert "draw_historical_create();" in read("src/ui/map_hub.cpp")
    assert "draw_disk_window();" in read("src/ui/map_hub.cpp")  # upstream 1.42
    assert "STAR Mobility" in read("src/ui/route_import_window.cpp")
    assert "STAR Mobility" in read("src/routegen/line_index.inc.cpp")
    osm = read("src/routegen/osm_data.cpp")
    assert "lombardia-trenord" in osm          # Renew official Trenord GTFS
    assert "write_cache_atomic" in osm          # Renew gentle Overpass cache
    assert "local_region.hpp" in osm            # upstream 1.42 Geofabrik region
    assert "safe_crt::u8_path" in read("src/routegen/route_map_gen_build.inc.cpp")


def test_no_conflict_markers_or_deprecated_crt():
    for base in (ROOT / "src", ROOT / "include"):
      for f in base.rglob("*"):
        if f.is_file() and f.suffix in (".cpp", ".hpp", ".inc", ".md", ".txt"):
            s = f.read_text(encoding="utf-8", errors="ignore")
            assert "<<<<<<<" not in s, f
            if f.suffix in (".cpp", ".hpp", ".inc"):
                assert "std::getenv(" not in s, f
                assert "::u8path(" not in s, f
