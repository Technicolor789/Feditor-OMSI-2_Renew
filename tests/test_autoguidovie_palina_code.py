from pathlib import Path
UI=Path(__file__).parents[1]/"src/ui/historical_create_window.cpp"
def test_palina_exact_format():
 t=UI.read_text()
 assert "code.size() != 6" in t and "std::isalpha" in t and "std::isdigit" in t
 assert "3 lettere + 3 numeri" in t and "PLT081" in t and "PLT082" in t
def test_realtime_no_session():
 t=UI.read_text()
 assert "https://tools.autoguidovie.it/agiwebtools/realtimeMobile.aspx?lotto=SE" in t
 assert "(S(" not in t
 assert "NON CONOSCO IL CODICE FERMATA" in t
def test_z509_star_kept():
 t=UI.read_text(); assert "z509 = STAR Mobility" in t
