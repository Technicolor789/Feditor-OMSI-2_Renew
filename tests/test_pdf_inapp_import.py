import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
def read(p): return (ROOT / p).read_text(encoding="utf-8", errors="ignore")
def test_pdf_buttons_in_app_no_browser():
    ui = read("src/ui/route_import_window.cpp")
    assert "open_source_url" not in ui and "ShellExecute" not in ui
    for label in ["STAR Mobility PDF orari", "AGI Milano Sud-Est PDF orari", "APAM PDF orari completi", "ASF Autolinee sito/PDF orari"]:
        assert f'"{label}"' in ui
    assert ui.count(", true}") >= 30
def test_historical_pdf_buttons_in_app():
    h = read("src/ui/historical_create_window.cpp")
    assert 'start_pdf_inapp(reg_ops[i].pdf_complete)' in h
    assert 'start_pdf_inapp(reg_ops[i].pdf_stop)' in h
    assert "Importa PDF orari palina Autoguidovie in Feditor" in h
    assert "start_pdf_inapp(url)" in h
def test_pdf_text_extraction_sidecar():
    cpp = read("src/routegen/osm_data.cpp")
    for needle in ["pdf_extract_text", "pdf_inflate", "FlateDecode", "sidecar", ".json", "codici linea", "orari HH:MM"]:
        assert needle in cpp
    assert "preview_pdf_path" in read("src/routegen/osm_data.hpp")
def test_pdf_preview_import_button():
    ui = read("src/ui/route_import_window.cpp")
    assert "Importa PDF in Feditor (sidecar orari, OK mio)" in ui
    assert "Anteprima PDF dentro Feditor" in ui

def test_pdf_rectangle_separate_visible():
    ui = read("src/ui/route_import_window.cpp")
    # Ovi 2026-12-29: separate visible rectangle with its own URL field
    assert "Inserire link PDF orari completi oppure singola fermata" in ui
    assert 'BeginChild("##pdf_box"' in ui and "ImGuiChildFlags_Borders" in ui
    assert "char pdf_url[1024]" in ui and '"##pdf_url"' in ui
    assert "Leggi PDF / Anteprima" in ui
    assert "Scegli PDF dal computer..." in ui
    assert 'L"PDF orari (*.pdf)' in ui
    assert "start_pdf_url_preview" in ui and "start_pdf_path_preview" in ui
    assert "preview_owner" in ui  # preview only in its own box, no chaos
    assert 'draw_gtfs_preview(next, "pdf_box_preview", true)' in ui
    # GTFS box no longer mixes PDF in its label
    assert "Link al gtfs.zip oppure NeTEx" in ui
def test_pdf_buttons_point_to_rectangle_zone_decluttered():
    ui = read("src/ui/route_import_window.cpp")
    assert "nel riquadro PDF" in ui
    assert "if (src.pdf) start_pdf_url_preview(src.url)" in ui
    zone = ui.split("draw_lombardia_zone_panel",1)[1].split("void step_country",1)[0]
    for gone in ["STAR Mobility PDF orari","AGI Milano Sud-Est PDF orari","APAM PDF orari completi","ASF Autolinee sito/PDF orari"]:
        assert gone not in zone
    assert "rettangolo PDF sotto la barra di ricerca linee" in zone
def test_pdf_box_under_search_bar_not_mas_opciones():
    ui = read("src/ui/route_import_window.cpp")
    assert "void draw_pdf_box(bool* next)" in ui
    step = ui.split("void step_line()",1)[1].split("void step_what()",1)[0]
    # search bar first, then PDF rectangle immediately below it
    assert step.index('"##line"') < step.index("draw_pdf_box(nullptr)")
    assert step.index("draw_pdf_box(nullptr)") < step.index("draw_lombardia_zone_panel")
    more = ui.split("void draw_more(bool& next)",1)[1].split("void draw_lombardia_sources(bool& next) {",1)[0]
    assert 'BeginChild("##pdf_box"' not in more  # not hidden in Mas opciones
    assert 'draw_gtfs_preview(next, "pdf_box_preview", true)' in ui
if __name__ == "__main__":
    for name, fn in sorted(globals().items()):
        if name.startswith("test_"): fn(); print("OK", name)
