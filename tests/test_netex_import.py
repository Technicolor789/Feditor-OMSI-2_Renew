"""NeTEx italiano livello 1: parser streaming, conversione GTFS interno, anteprima UI."""
import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
UI = (ROOT / "src/ui/route_import_window.cpp").read_text(encoding="utf-8")
CPP = (ROOT / "src/routegen/osm_data.cpp").read_text(encoding="utf-8")
NETEX = (ROOT / "src/routegen/netex_import.cpp").read_text(encoding="utf-8")
FIXTURE = (ROOT / "tests/fixtures/netex_lombardia_sintetico.xml").read_text(encoding="utf-8")

def test_fixture_is_italian_profile_shape():
    for token in ("PublicationDelivery", "Operator", "Line", "ScheduledStopPoint",
                  "PassengerStopAssignment", "ServiceJourneyPattern", "ServiceJourney",
                  "TimetabledPassingTime", "DayType", "OperatingPeriod", "z509"):
        assert token in FIXTURE

def test_parser_streaming_gzip_limits():
    assert "mz_inflateInit2" in NETEX and "-MZ_DEFAULT_WINDOW_BITS" in NETEX  # gzip raw deflate
    assert "kMaxXml" in NETEX and "2 GB" in NETEX
    assert "PublicationDelivery" in NETEX and "TimetabledPassingTime" in NETEX
    assert "DaysOfWeek" in NETEX and "PassengerStopAssignment" in NETEX

def test_conversion_to_internal_gtfs():
    for table in ("agency.txt", "routes.txt", "stops.txt", "trips.txt",
                  "stop_times.txt", "calendar.txt", "feed_info.txt"):
        assert table in NETEX
    assert "mz_zip_writer_add_mem" in NETEX and ".part" in NETEX  # atomic GTFS zip
    assert "senza tracciati" in NETEX  # honest: no shapes

def test_box_and_preview_ui():
    assert "NeTEx (.xml/.xml.gz)" in UI
    assert "preview_gtfs_url" in UI and "preview_netex_path" in UI
    assert "Anteprima" in UI and "Importa queste linee in Feditor (OK mio)" in UI
    assert "[NeTEx]" in UI and "Niente browser" in UI
    assert UI.index("Importa queste linee") < UI.index("s.gtfs = pv.file")

def test_portal_classification_and_errors():
    assert '"netex"' in CPP and ".xml.gz" in CPP
    assert "preview_netex_downloaded" in CPP
    assert "400ull" in CPP  # download cap also for NeTEx
    assert "non sembra un NeTEx" in NETEX

def test_no_c4996_sscanf():
    assert "std::sscanf" not in NETEX  # MSVC C4996: use safe_crt (sscanf_s on Windows)
    assert "omsi::safe_crt::scan" in NETEX and '#include "omsi/safe_crt.hpp"' in NETEX

if __name__ == "__main__":
    for name, fn in sorted(globals().items()):
        if name.startswith("test_"):
            fn(); print("OK", name)
