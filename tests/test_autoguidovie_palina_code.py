from pathlib import Path
UI=Path(__file__).parents[1]/"src/ui/historical_create_window.cpp"
DOC=Path(__file__).parents[1]/"docs/autoguidovie-palina-realtime-28-dicembre.md"
def test_palina_exact_format():
 t=UI.read_text()
 assert "code.size() != 6" in t and "std::isalpha" in t and "std::isdigit" in t
 assert "3 lettere + 3 numeri" in t and "PLT081" in t and "PLT082" in t
def test_realtime_no_session():
 t=UI.read_text()
 assert "realtimeMobile.aspx?lotto=" in t
 assert "realtimeDesktop.aspx?lotto=" in t
 assert "(S(" not in t
 assert "NON CONOSCO IL CODICE FERMATA" in t
def test_agi_lotti_selector_uppercase_allowlist():
 t=UI.read_text(); d=DOC.read_text()
 for label in ["SE - Sud Est","MB - Monza Brianza","PD - Paderno Dugnano","CR - Cremona","PV - Pavia"]:
  assert label in t
 assert 'agi_lotti_codes[] = {"SE", "MB", "PD", "CR", "PV"}' in t
 assert "Lotto AGI Real Time" in t and "maiuscole" in t
 assert "(S(rbs" not in d and "nessuna sessione" in d.lower() or "Nessuna sessione" in d
 for code in ["`SE`","`MB`","`PD`","`CR`","`PV`"]:
  assert code in d
def test_z509_star_kept():
 t=UI.read_text(); assert "z509 = STAR Mobility" in t
