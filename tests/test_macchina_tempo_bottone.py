from pathlib import Path
r=Path(__file__).resolve().parents[1]
route=(r/'src/ui/route_import_window.cpp').read_text()
hist=(r/'src/ui/historical_create_window.cpp').read_text()
hub=(r/'include/ui/map_hub.hpp').read_text()
assert 'Macchina del tempo' in route and 'open_historical_create_city' in route
assert route.index('draw_pdf_box(nullptr)') < route.index('Macchina del tempo')
assert 'open_historical_create_city(const std::string& city)' in hub
assert "city.substr(0, city.find(','))" in hist  # Viareggio, Tuscany -> Viareggio
assert 'periodo stampato nel PDF copre' in hist
assert 'Wayback da solo = giallo' in hist
assert 'GTFS moderno mai rietichettato' in hist
assert 'Fonte PDF Lazzi Casoli 2005' in hist and '14/11/2005' in hist
print('4/4 macchina tempo bottone OK')
