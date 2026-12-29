# Merge Feditor 1.43 in Renew — 29 dicembre 2026

Upstream: FelixAyram/Feditor-OMSI-2, release **v1.43**
(commit `d9f002c3d43fcc3e75135fd5c1b63c7e09527ac0`), che include anche la
1.42. Merge diretto 1.41 → 1.43 nel branch `linea-storica-2005`,
preservando Renew: finestra anno+città, operatori Lombardia nel dropdown
(STAR, AGI, AddaBus, Trenord, Arriva, ASF, APAM, Linee Lecco), GTFS
ufficiale Trenord, piazzole bus, guardia tile, Overpass gentile, pulizia
warning (nuovi `getenv`/`u8path` upstream convertiti a `safe_crt`).

## Updater e contatore: spenti di default in Renew

L'auto-update upstream scarica lo zip ufficiale senza verifica firma/hash
e lo spacchetta sopra la cartella di installazione: in Renew
cancellerebbe tutte le modifiche Renew. Per questo in Renew:

- controllo aggiornamenti **spento** di default;
  riaccendibile solo con `FEDITOR_RENEW_UPDATE_CHECK=1`;
- contatore utenti **spento** di default;
  riaccendibile solo con `FEDITOR_RENEW_COUNT=1`;
- `FEDITOR_NO_UPDATE_CHECK=1` / `FEDITOR_NO_COUNT=1` restano validi;
- la finestra novità 1.43 si mostra comunque (non usa la rete).

## Limiti onesti

- Asset binari upstream nuovi (11 JPG: facciate inglesi e card novità
  bridge/tower/tram) non caricabili via snapshot testuale: le card novità
  possono mancare dell'immagine, le facciate inglesi nuove possono
  mancare della texture finché non arrivano in altro modo.
- Build Windows da confermare sul PC di Ovi (`git pull` + rebuild).
