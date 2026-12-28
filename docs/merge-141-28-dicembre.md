# Feditor 1.41 in Renew — 28 dicembre 2026

Versione modificata basata su Feditor di FelixAyram:
https://github.com/FelixAyram/Feditor-OMSI-2

Upstream verificato: release **v1.41**, pubblicata il 28 dicembre 2026,
commit `8097df5f77de697ebc90926f8db097d7ecdaf653`. Grazie a **Luciano**
(amico del cuore di Ovi) per la segnalazione: le tre idee principali sono
sue, come dice anche il creatore nelle note ufficiali.

## Novità 1.41 (note ufficiali, parole semplici)

- **Fermate italiane:** linea gialla intorno alla fermata e «BUS» dipinto
  alle due estremità.
- **Dossi e attraversamenti rialzati:** dove OpenStreetMap li segna, ora
  sporgono davvero dalla strada; rampe con strisce gialle (Regno Unito
  mantiene il suo stile).
- **Campeggi:** casette con veranda, caravan e tende, in file.
- Rigenerare la mappa per vedere le novità.
- **Contatore utenti:** Feditor scarica una volta un piccolo file da GitHub
  per sapere quanti lo usano; non manda dati personali, si spegne con
  `FEDITOR_NO_COUNT=1` (o `FEDITOR_NO_UPDATE_CHECK=1`).
- **Donazioni:** Feditor resta gratis; nuove vie di supporto nel README.

## Merge in Renew

- Zero conflitti testuali nei file codice; audit warning: contatore utenti
  adattato a `safe_crt::env_cached` (niente `getenv`/C4996), shadowing
  `h` in junction_gen e `at` in route_map_gen_build corretti.
- Renew preservato: finestra anno+città, operatori per regione/z509 STAR,
  Instant System 97/110, piazzole bus, guardia tile, Overpass gentile,
  pulizia warning.
- Limite: asset binari upstream (`assets/ui/news/italy.jpg`, QR donazioni
  PNG) non caricabili via snapshot testuale; la card novità "italy" può
  mancare dell'immagine finché non arriva in altro modo.
