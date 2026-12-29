import pathlib
ROOT = pathlib.Path(__file__).resolve().parents[1]
def read(p): return (ROOT / p).read_text(encoding="utf-8", errors="ignore")
def test_pdf_buttons_in_app_no_browser():
    ui = read("src/ui/route_import_window.cpp")
    assert "open_source_url" not in ui and "ShellExecute" not in ui
    for label in ["STAR Mobility PDF orari", "AGI Milano Sud-Est PDF orari", "APAM PDF orari completi", "ASF Autolinee sito/PDF orari"]:
        assert f'"{label}"' in ui
    assert ui.count(", true}") >= 40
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
if __name__ == "__main__":
    for name, fn in sorted(globals().items()):
        if name.startswith("test_"): fn(); print("OK", name)
