# Mappa reale Toscana per OMSI 2 — strade, edifici, fermate

Chiarimento utente: Feditor deve fare una **mappa reale della Toscana**,
con strutture/edifici/strade, non solo linee e orari. Anno+città sceglie
linee storiche; il luogo vero viene da dati geografici reali.

## Fonti e licenze

- **OpenStreetMap** (strade, edifici, fermate, ferrovia, acqua, parchi):
  licenza ODbL 1.0. Attribuzione "© OpenStreetMap contributors" nella
  mappa pubblicata; database derivati distribuiti pubblicamente restano
  share-alike. Niente tile scraping abusivo: estratti/Overpass con
  rate limit e cache.
- **Ortofoto Regione Toscana**: dataset regionali (es. ortofoto 2021/
  2023, GSD 20 cm) dichiarati CC BY 4.0 nei metadati; attribuire
  Regione Toscana e verificare licenza del singolo dataset prima di
  ridistribuire texture. Uso come riferimento editor e, se licenza lo
  consente, texture terreno.
- **Foto aerea Google/Bing**: mai scaricare/ridistribuire in mappa
  pubblicata; solo consultazione secondo i loro termini.
- **PDF orari**: originali non ripubblicati; fatti estratti + link fonte.

## Pipeline generazione

1. **Area**: centro città/linea + raggio; tile OMSI 300×300 m.
   Prima corridoio linea (buffer fermate/percorso), poi allargare.
   Esempio raggio 1500 m = 10×10 tile = 100 tile.
2. **Strade → spline**: classe `highway` OSM decide larghezza/corsie;
   `oneway`, `maxspeed`, `surface`, ponti/tunnel portati dietro;
   incroci dai nodi condivisi, attraversamenti dove marciapiede
   incrocia strada. Percorso bus instradato sulle strade vere.
3. **Edifici → volumi**: impronte `building` estruse; altezza da
   `height`/`building:levels` se presente, altrimenti fallback
   dichiarato per tipo edificio e marcato "stimato". Facciate
   procedurali per tipo (residenziale, industriale, chiesa, stazione),
   mai foto di facciate altrui senza licenza.
4. **Fermate**: nodi `bus_stop`/`platform` OSM abbinati ai nomi fermata
   dell'orario storico; nomi ambigui confermati visivamente dall'utente
   una volta, poi salvati. Palina/pensilina oggetti OMSI standard.
5. **Contesto**: ferrovia/stazioni, fiumi/mare, parchi, campi,
   landmark (ospedale, scuola) come etichette/volumi semplici.
6. **Terreno**: heightmap DEM se fonte con licenza configurata;
   altrimenti tile piatte dichiarate, niente colline inventate.
7. **Linee storiche sopra**: percorso, fermate, orari dal semaforo
   verde/giallo; metadati mappa con anno fonte, operatore, URL,
   licenze OSM/ortofoto, incertezze.

## Onestà storica

Geometria OSM/ortofoto è di oggi. Anno storico vale per linee/orari;
edifici/strade del 2005 solo se fonti datate li provano. Una linea
2005 su viabilità 2026 si etichetta esattamente così, non "mappa 2005"
intera. Dove una strada/fermata storica non esiste più: segnaposto
dichiarato o percorso alternativo mostrato all'utente, mai inventato
in silenzio.

## Strumento

`tools/map_plan.py --lat <lat> --lon <lon> --radius-m 1500` calcola
bbox, tile, query Overpass per layer e note licenza. Non scarica
nulla: download/cache OSM e generazione tile sono il passo C++ dopo.

## Prova Viareggio 2005 (28 dicembre 2026)

- `tools/osm_tile_plan.py`: download/cache Overpass (cache locale, raw non
  committato), classificazione strade/edifici-strutture/fermate/ferrovia/
  acqua/parchi, assegnazione tile OMSI 300 m.
- Risultato centro Viareggio raggio 900 m: griglia 6x6 = 36 tile (30 con
  elementi), 530 strade, 10.063 edifici, 20 fermate, 21 ferrovia, 1 acqua,
  25 parchi. Dettaglio: `docs/viareggio-2005-osm-tile-plan.json`.
- Licenza OSM ODbL, attribuzione © OpenStreetMap contributors.
- Finestra C++ `src/ui/historical_create_window.cpp`: menu Mappe →
  "Linea storica: anno + città…", anno+città+Crea, verde Viareggio 2005
  Lazzi, pulsante verso generazione mappa reale esistente (OSM oggi).
- Non ancora: ricerca Wayback dentro C++, applicazione automatica orari
  storici alla mappa generata, build Windows verificata (serve workflow
  manuale / PC Windows).
