import pathlib
root = pathlib.Path(__file__).resolve().parents[1]
hist = (root/"src/ui/historical_create_window.cpp").read_text()
wiz = (root/"src/ui/route_import_window.cpp").read_text()
hdr = (root/"include/omsi/historical_year.hpp").read_text()
hub = (root/"include/ui/map_hub.hpp").read_text()
checks = [
 ("Crea mappa anno" in hist and "crea_mappa_anno" in hist, "bottone crea mappa anno in finestra storica"),
 ("Percorsi e aziende dell'anno scelto" in hist, "sezione percorsi/aziende anno"),
 ("operators_for_year" in hist and "proven_routes" in hist, "aziende+percorsi da header anno"),
 ("operator_fits_year" in hist, "Wayback filtrato per era anno"),
 ("export_year_map_plan" in hist and "feditor_mappa_" in hist, "piano mappa anno JSON"),
 ("BeginDisabled" in hist and "Verdict::Red" in hist, "rosso disabilita crea"),
 ("Crea mappa anno" in wiz and "hist_year" in wiz, "wizard anno+bottone"),
 ("open_historical_create_city_year" in wiz and "open_historical_create_city_year" in hub, "preset citta+anno"),
 ("CLAP" in hdr or "versilia_eras" in hdr, "ere Versilia CLAP"),
 ("year >= 2021" in hdr and "year <= 2021" in hdr, "AT solo dal 2021, predecessori prima"),
 ("mai rietichettato" in hist or "never relabelled" in hdr, "semaforo onesto"),
 ("era_note_for_year" in hdr and "CLAP fino al 2004" in hdr, "esempio 2007 CLAP->VaiBus"),
 ("VaiBus (CLAP + Lazzi + C.LU.B.)" in hist, "azienda VaiBus in lista anno"),
 ("year <= 2004" in hdr, "CLAP a se solo fino 2004"),
]
for ok, name in checks:
    assert ok, name
print(f"{len(checks)}/{len(checks)} ok")
