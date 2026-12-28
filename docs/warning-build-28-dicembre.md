# Warning di build puliti (28 dicembre 2026)

Ovi ha chiesto perché i warning della build non venivano corretti: aveva
ragione, ora sono corretti alla sorgente, senza sopprimerli e senza cambiare
il comportamento del programma.

## Rust (nella patch openOMSI, `patches/openOMSI-feditor.patch`)

- `ai_traffic/two_wheels.rs`: `lim0` partiva con un valore che veniva sempre
  sovrascritto in entrambi i rami; ora è dichiarato senza valore iniziale.
- `ai_traffic/two_wheels.rs`, `rider_near`: tolto `let st = &c.state;`
  inutilizzato.
- `rigid/body.rs`, `air_and_road`: `force` partiva da ZERO ma veniva sempre
  riassegnato (ramo realistico e ramo normale); ora dichiarato senza valore
  iniziale, `torque` resta ZERO perché nel ramo normale non viene toccato.

## C++ (`src/routegen/graph.cpp`)

- Tolta la variabile `f` inutilizzata (C4189).
- Rinominate le variabili che oscuravano un parametro o una locale
  (C4456/C4457): `d` → `heading_dir`/`dir`/`seg`, `at` → `along_at`,
  `ring` → `ring_need`, `n` → `walls`.
- Cercati anche gli altri shadowing nello stesso file con
  `g++ -Wshadow -Wall -Wextra`: rinominati pure `struct Step` locale → `Hop`,
  il parametro `corridor` di `near_route` → `within`, `v` → `val`,
  `on`/`at` in `unfold` → `dir`/`along`. Dopo le rinomine g++ non segnala
  più nessun warning in graph.cpp; match_shape.cpp era già pulito.

## Fuori scope / da verificare alla prossima build

- Altri file non ricompilati nell'ultima build possono ancora avere warning
  propri (per esempio i C4996/C4244 visti in build precedenti): non sono
  stati toccati qui per non cambiare comportamento alla cieca. Se ricompaiono
  nel log, si correggono allo stesso modo, file per file.
- La prova vera è la build Windows: `git pull`, poi `build.bat` (la patch
  openOMSI cambiata viene riapplicata da sola dal build).
