# Provider OpenStreetMap: fallback gentile (verifica 29 dicembre 2026)

Caso: anteprima Binasco, 8 tile senza strade, "OpenStreetMap non ha risposto".
Domanda di Ovi: un provider alternativo che aiuti, senza chiave e senza martellare.

## Usati (già nel codice, ora deduplicati e collegati all'anteprima)

| Provider | Endpoint | Termini | Ruolo |
|---|---|---|---|
| Overpass principale (FOSSGIS) | `https://overpass-api.de/api/interpreter` | Istanza pubblica OSM wiki, fair use: <10.000 query/giorno e <1 GB/giorno non disturba; niente uso regolare pesante | Primo mirror |
| Private.coffee (ex kumi.systems) | `https://overpass.private.coffee/api/interpreter` | Istanza pubblica OSM wiki: "feel free to use in any project", nessun rate limit pubblicato, avvisare per uso su larga scala | Secondo mirror |
| Britain and Ireland (atownsend) | `https://overpass.atownsend.org.uk/api/interpreter` | Istanza regionale pubblica OSM wiki, solo Gran Bretagna/Irlanda, IPv6 only, policy sul sito; alias h24 deduplicato | Solo se ogni bbox della query è in copertura |
| MapRVA Virginia | `https://overpass.maprva.org/api/interpreter` | Istanza regionale pubblica OSM wiki, solo Virginia | Solo se ogni bbox della query è in copertura |
| Ethiopia OpenPlaceGuide | `https://ethiopia.overpass.openplaceguide.org/api/interpreter` | Istanza regionale pubblica OSM wiki, solo Etiopia, risorse condivise | Solo se ogni bbox della query è in copertura |
| VK Maps | `https://maps.mail.ru/osm/tools/overpass/api/interpreter` | Termini pubblici "feel free", ma wiki OSM la segna temporaneamente sospesa (verifica 30/12/2026) | Registrata ma disabilitata finché la wiki non la riattiva |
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

## Aggiornamento 30 dicembre 2026 — altri provider (wiki List of OSM-based services)

Fonti usate: wiki OSM "Overpass API" (istanze pubbliche globali/regionali e policy)
e "List of OSM-based services" fornita da Ovi. Da quella lista, MapLark e
overpass.ch richiedono chiave/pagamento e la maggior parte degli altri servizi sono
mappe/routing/geocoding, non strade grezze: non aggiunti. BBBike è in lista e offre
estratti e un Overpass Berlino/Brandeburgo fair-use, ma il suo robots.txt chiede ai
programmi automatici di non scaricare i `.pbf` e l'endpoint API Berlino non è
pubblicato in modo verificabile: niente download automatico BBBike, solo uso manuale
dal sito se Ovi vuole. Estratti OSM France e Movisda sono provider pubblici ODbL
noti, ma senza policy di download scritta verificata e senza integrazione dedicata
non vengono interrogati in automatico; la riserva su disco resta Geofabrik
(scaricata una volta col bottone, ODbL, attribuzione OpenStreetMap).

Ora il registro provider in `osm_data.cpp` ha nome, URL, attivo/sospeso,
globale/regionale e copertura. Query senza bbox: solo globali attivi. Query con
bbox: regionali solo se ogni bbox sta dentro la loro copertura, mai a indovinare.
Alias deduplicati (kumi=Private.coffee, h24=atownsend). Regole gentili invariate:
max 2 richieste insieme, riposi per provider rispettati e salvati su disco,
backoff con jitter, cache atomica/vecchia, Geofabrik su disco prima dei server in
anteprima. Prova puntuale 30/12/2026 con query minuscola: principale e atownsend
ed Etiopia hanno risposto 200; Private.coffee 504 e VK/MapRVA timeout in quel
momento — è esattamente per questo che esistono riposo e fallback, non martellamento.

## Aggiornamento 30 dicembre 2026 sera — mappa non generata, errore spagnolo

Segnalazione Ovi: la mappa non si genera, errore tipo "volver a intentarlo o
bajar las calles". Diagnosi: in generazione `fetch_features` chiedeva prima i
provider Overpass e usava il respaldo Geofabrik solo dopo il fallimento dei
gruppi tile; in anteprima succedeva lo stesso (due giri provider prima del
respaldo sul PC). Inoltre il conteggio dei gruppi mancanti poteva essere
sbagliato senza callback di progresso, l'errore finale era spagnolo generico e
il fallback OSM API 0.6 non divideva i box cittadini troppo densi (HTTP 400
per limite nodi).

Ora: Geofabrik presente sul PC viene letto PRIMA dei provider sia in
anteprima (ogni batch) sia in generazione (una lettura sola, mai riletta per
ogni gruppo fallito); cache fresca resta prima in anteprima. Se il respaldo
manca o non si legge: cache vecchia, provider leciti con riposi/backoff
invariati, poi OSM API con box divisi in quattro al massimo due volte e cache
per sotto-box. Errore e log in italiano con gruppi falliti/non ancora chiesti
e passo concreto: «Riprova strade mancanti» oppure download una-tantum
Geofabrik in Zona. Anti-crash invariato: soglie tile/strade/incroci/km e
blocco mappa incompleta non sono stati indeboliti.
