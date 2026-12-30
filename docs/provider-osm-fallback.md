# Provider OpenStreetMap: fallback gentile (verifica 29 dicembre 2026)

Caso: anteprima Binasco, 8 tile senza strade, "OpenStreetMap non ha risposto".
Domanda di Ovi: un provider alternativo che aiuti, senza chiave e senza martellare.

## Usati (già nel codice, ora deduplicati e collegati all'anteprima)

| Provider | Endpoint | Termini | Ruolo |
|---|---|---|---|
| Overpass principale (FOSSGIS) | `https://overpass-api.de/api/interpreter` | Istanza pubblica OSM wiki, fair use: <10.000 query/giorno e <1 GB/giorno non disturba; niente uso regolare pesante | Primo mirror |
| Private.coffee (ex kumi.systems) | `https://overpass.private.coffee/api/interpreter` | Istanza pubblica OSM wiki: "feel free to use in any project", nessun rate limit pubblicato, avvisare per uso su larga scala | Secondo mirror |
| VK Maps | `https://maps.mail.ru/osm/tools/overpass/api/interpreter` | Istanza pubblica OSM wiki: "feel free to use our services in any project", nessun limite dichiarato | Terzo mirror |
| Geofabrik extract | `https://download.geofabrik.de/index-v1.json` + `.osm.pbf` regionale | Download pubblico gratuito, dati ODbL 1.0: attribuzione OpenStreetMap, database derivati stessa licenza. Italia Nord-Ovest ~571 MB, Italia ~2,1 GB (29/12/2026) | Riserva su disco: scaricato una volta solo se l'utente preme il bottone, poi anteprima e generazione leggono da lì |
| OSM API 0.6 (editing) | `https://api.openstreetmap.org/api/0.6/map.json?bbox=...` | Solo fallback piccolo: policy "not for read-only purposes", max 0,25 gradi², max 2 thread download, User-Agent identificativo | Ultima risorsa per singola box, con cache |

Regole gentili già presenti e mantenute: max 2 richieste Overpass insieme in tutto
il programma, riposo per server rispettato davvero (429: Retry-After o almeno 60 s;
502/503/504: 90 s; connessione caduta: 45 s), backoff 4→8→16 s con jitter, cache
atomica `.part`+rename, cache vecchia usata quando nessuno risponde, niente retry
a raffica. User-Agent identificativo `Feditor-Renew/1.44 (+repo)` su tutte le
chiamate OSM/Geofabrik (i default generici vengono rifiutati).

Correzioni di questo giro:
- `overpass.kumi.systems` e `overpass.private.coffee` sono lo stesso servizio
  (kumi rinominato): elencarli entrambi chiedeva due volte allo stesso provider.
  Resta solo il nome attuale.
- L'anteprima non usava la riserva Geofabrik (solo la generazione la usava):
  ora le tile mancanti escono dall'estratto su disco se presente.
- Se l'estratto non c'è, la finestra anteprima offre il bottone di download
  una-tantum con nome regione e MB, invece di lasciare solo "aspetta OSM".

## Scartati, perché

- **overpass.openstreetmap.fr**: non più nella lista pubblica OSM wiki, endpoint
  storico solo http, lag dichiarato ~10 h. Non affidabile come fallback.
- **overpass.openstreetmap.ru**: in lista ma policy non dichiarata ("?").
- **overpass.osm.ch**: solo Svizzera, uso da chiedere.
- **NextGIS / overpass.ch / Geofabrik Overpass / Overspan / MapLark**: chiave API
  richiesta (gratis o a pagamento); Ovi ha chiesto senza chiave. Geofabrik
  Overpass è a pagamento (~€80/mese), l'extract Geofabrik invece è gratis.
- **Nominatim / Photon / OSRM**: geocoding/routing, non danno le strade grezze
  per tile che servono a Feditor.
- **Tile raster OSM**: policy vieta download in massa/offline; e sono immagini,
  non vettori stradali.
- **Google/Bing**: niente strade vettoriali scaricabili nei termini.

## Limite onesto

Se nessun mirror risponde e l'estratto Geofabrik non è ancora stato scaricato,
le tile restano mancanti finché un mirror torna o l'utente scarica la riserva
(~571 MB per il Nord-Ovest, una volta sola). La mappa non viene generata
incompleta fingendo che sia completa.

## Aggiornamento 30 dicembre 2026 — linee Peschiera Borromeo

Screenshot: ogni linea (66 R, 973 R/A, 926 R/A, 902 R/A, 901 R) con
"I server di OpenStreetMap non rispondono", pur con orari e km presenti.
Causa nel codice: in anteprima il fallback Geofabrik valeva solo per i batch
dei tile della linea; i batch strade adiacenti e relazioni altre-linee
uscivano prima, quindi restavano mancanti anche con l'estratto su disco.
Ora: Geofabrik per ogni batch anteprima, retry gentile 2 giri per tutti
(riposi/backoff in overpass()), cache vecchia tenuta, bottone italiano
"Riprova strade mancanti (con calma)" / "Usa respaldo Geofabrik ora" e
stato in italiano che distingue linee/orari presenti da strade mancanti.
