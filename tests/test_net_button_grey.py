"""NET Asset 131272 button stayed grey (Ovi 2026-12-29 sera).

Cause: the zone panel lives in step_line(), where the GTFS/NeTEx box
(Mas opciones) is not drawn. draw_gtfs_preview returned early on
preview_owner mismatch before polling, and the zone panel showed no
preview, so a finished job was never collected: gtfs_url_job stayed
valid forever and every in-app button stayed disabled/grey.
"""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
UI = (ROOT / "src/ui/route_import_window.cpp").read_text()


def test_poll_before_owner_return():
    body = UI.split("void draw_gtfs_preview", 1)[1]
    assert body.index("poll_gtfs_preview();") < body.index("preview_owner !=")


def test_zone_panel_shows_preview():
    panel = UI.split("void draw_lombardia_zone_panel", 1)[1].split("void step_country", 1)[0]
    assert "131272" in panel  # NET button is here
    assert 'draw_gtfs_preview(nullptr, "zone_preview")' in panel


if __name__ == "__main__":
    test_poll_before_owner_return()
    test_zone_panel_shows_preview()
    print("2/2 OK")
