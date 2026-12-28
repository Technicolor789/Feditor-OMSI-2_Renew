# Warning wave 4 + fix stp (28 dicembre 2026)

- `mod_coop.inc.cpp`: errore `stp` non dichiarato (righe 1185-1191). Causa: `stp`
  (`panel.imgui_state()`) era dichiarato dentro il blocco F7, il blocco hint
  "driving keys" e' un blocco fratello. Ora anche il blocco hint dichiara il
  proprio `auto& stp = panel.imgui_state();` (stessa variabile panel, nessuna
  invenzione).
- `route_map_gen*`: rinomine locali C4458/C4456 con audit di scope completo
  (made->made_photo, inner->inner_rings, part->part_no/tile_parts/part_frac/
  part_of_way/part_walls, asked->photo_asked/shore_asked/asked_set,
  told->photo_told/report_progress, lots->lots_made, plates->na_plates,
  share->share_of, walks->walks_n, decks->has_decks, fit->fit_n, k->k_strokes,
  l->seg_len, d->day_i, real->real_lap). Solo occorrenze codice nello scope
  della dichiarazione; stringhe/commenti intatti.
- `draw.cpp`: inner `reuse` -> `reuse_rails` (C4456).
- `crash_report.cpp`: 3x `std::strncat` -> `omsi::safe_crt::append_cstr`.
  Sweep testo src/+include/ (639 file, terze parti escluse): nessun altro
  strncat/strcat/strcpy fuori da safe_crt.
- Nessuna soppressione globale, comportamento invariato. Prova vera: build
  Windows di Ovi.
