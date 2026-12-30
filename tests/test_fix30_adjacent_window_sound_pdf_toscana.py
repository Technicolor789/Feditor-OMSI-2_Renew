import pathlib
B=pathlib.Path(__file__).resolve().parents[1]
def read(p): return (B/p).read_text(errors="ignore")
def test_adjacent_caps():
 g=read("src/routegen/graph.cpp")
 assert "kMaxAdjacentRuns = 6000" in g and "kMaxAdjacentSegs = 30000" in g
 assert "n < 20000" in g
def test_window_fixed():
 t=read("src/ui/route_preview_window.cpp")
 assert "NoResize" in t and "200.f, all.x * 0.32f" in t and "180.f, all.x * 0.27f" in t
 assert "TextWrapped(\"%s\", tr_lit(\"Faltan calles" not in t
 assert "Mancano strade" in t
def test_sound_button():
 t=read("src/ui/route_preview_window.cpp")
 assert "Suono: OFF" in t and "set_app_session_mute" in t
def test_pdf():
 t=read("src/routegen/osm_data.cpp")
 assert "hex strings" in t and "t[2] = ':'" in t and "numeric-only line codes" in t
def test_toscana():
 t=read("src/ui/historical_create_window.cpp")
 for s in ["CTT Nord","invernale/scolastico","vacanziero","Autunno/primavera non sono libretti","verde se periodo stampato"]:
  assert s in t, s
if __name__=="__main__":
 for n,f in list(globals().items()):
  if n.startswith("test_"): f(); print(n,"OK")
