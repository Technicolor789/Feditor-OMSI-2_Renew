# Warning build Feditor 1.40 (28 dicembre 2026)

Puliti i warning del log Windows delle 21:00, senza soppressioni globali e senza cambiare comportamento:

- C4456 (shadowing): rinominate le variabili locali in turns.cpp, art.cpp, route_edits.cpp e junction_gen.cpp (least/tg/nb/hz/approach/ts/fr/raised/t).
- C4996 u8path: sostituito con `fs::path(std::u8string(...))` in fronts.cpp, street_look.cpp, omsi_textures.cpp.
- C4996 getenv/fopen/strncat/sscanf: nuovo helper portabile `include/omsi/safe_crt.hpp` con `_dupenv_s`/`fopen_s`/`strncat_s`/`sscanf_s` su Windows e forme plain altrove.
- C4100: parametri non usati `panel`/`last_cat_sel` commentati nella firma.
- C4244: cast esplicito float->int per il raggio visuale nelle impostazioni editor.

Prova vera: build Windows sul PC di Ovi (pull + build.bat). Se restano warning nuovi, si correggono file per file dal log.
