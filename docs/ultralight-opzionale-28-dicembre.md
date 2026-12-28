# Ultralight SDK: opzionale, non serve installarlo (28 dicembre 2026)

Nella build Windows di Ovi compariva:

```
CMake Warning at CMakeLists.txt:262 (message):
  Ultralight SDK not found at - map editor web UI disabled
```

## Che cos'è

Ultralight è un motore per interfacce HTML/JS dentro l'app. In Feditor
serve solo alla **interfaccia web del map editor** (pannelli HTML/JS
ricaricabili con F5 senza ricompilare il C++).

## È obbligatorio?

No, è **opzionale**:

- `OMSI_ULTRALIGHT_ROOT` è vuoto di default in `CMakeLists.txt`.
- Solo se esiste `include/Ultralight/Ultralight.h` sotto quella cartella
  CMake definisce `OMSI_ULTRALIGHT_UI=1` e linka AppCore/Ultralight/
  UltralightCore/WebCore.
- Senza SDK la build continua e finisce normalmente (provato dalla build
  di Ovi: `Done: build\Release\omsi_f4_viewer.exe`); resta disattivata
  solo l'interfaccia web del map editor. Tutto il resto dell'editor
  (finestra anno+città, anteprima linee, generazione mappa) funziona.

Non scarichiamo l'SDK: è un componente di terze parti con licenza propria
e per l'uso normale di Feditor Renew non serve. Se un domani servisse
l'interfaccia web, si valuta allora, con licenza chiara.

## Cosa è cambiato

- Il messaggio CMake non è più un `WARNING` giallo: è un `STATUS`
  bilingue che dice che l'SDK è opzionale, l'interfaccia web è
  disattivata e la build continua normalmente.
- Ultimo warning Rust pulito: in `rigid/body.rs` (`air_and_road`)
  `let mut force;` diventa `let force;`, perché `force` è assegnato una
  sola volta in entrambi i rami e mai modificato dopo. Patch
  `patches/openOMSI-feditor.patch` aggiornata con nuovo hash
  (`index cc8a6e7f3..ae13ac410`), verificata con `git apply` pulito sul
  file upstream al pin del submodule.
