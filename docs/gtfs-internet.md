# GTFS via internet (Renew)

Anno + città + Crea, ora anche con GTFS.zip aggiornati dai database ufficiali.
Regola onesta, uguale ai PDF storici: **il GTFS di oggi è di oggi**. Scrivere
2005 non lo trasforma in 2005. Verde solo se il periodo di servizio scritto
nel feed (`feed_info.txt`, altrimenti `calendar.txt`) copre l'anno chiesto.
Per un anno passato serve una **versione archiviata** del feed con periodo
che copre quell'anno, oppure il PDF datato (Lazzi 2005 resta verde da PDF).

## Sorgenti (verificate 2026-12-28, download diretto, nessuna chiave)

| Sorgente | URL | Licenza |
|---|---|---|
| Autolinee Toscane, linee regionali | `https://regionetoscana.smartregion.toscana.it/mobility/artifacts/gtfs` | CC-BY-4.0, attribuzione Regione Toscana — dati.toscana.it |
| GEST tramvia Firenze | dati.toscana.it, risorsa `gest.gtfs` | CC-BY-4.0 |
| Trenitalia (dataset Toscana) | dati.toscana.it, risorsa `trenitalia.gtfs` | CC-BY-4.0 |
| Trenord | dati.lombardia.it | CC-BY-4.0 |
| ATAC / Roma Mobilità | `https://romamobilita.it/sites/default/files/rome_static_gtfs.zip` | termini editore |
| Mobility Database, catalogo | `https://files.mobilitydatabase.org/feeds_v2.csv` | metadati CC0, feed: licenza editore |
| Transitland Atlas | github.com/transitland/transitland-atlas | catalogo CC-BY, feed: licenza editore |

Note: l'API REST Mobility Database richiede un token gratuito personale,
quindi Renew usa il CSV pubblico senza chiave e salta i feed che richiedono
autenticazione. Le versioni archiviate Transitland possono richiedere un
account: Renew apre la pagina del feed, non scarica dietro login. Nessuno
scraping vietato, nessuna chiave segreta nel codice.

Il feed regionale Toscana è grande (~200 MB zip, 948 linee): si scarica una
volta, poi cache con ETag/Last-Modified e sha256 (`~/.cache/feditor-renew/gtfs`,
oppure `$FEDITOR_CACHE`). Tetto download 400 MB.

## Uso

```powershell
python tools\gtfs_sources.py list --city Viareggio
python tools\gtfs_sources.py catalog --query toscane
python tools\gtfs_sources.py get at-toscana --year 2026
python tools\gtfs_sources.py get at-toscana --year 2005   # rosso onesto: feed attuale
python tools\gtfs_sources.py validate percorso\feed.zip --year 2005 --archived
```

Validazione strutturale: zip, file richiesti (agency/routes/stops/trips/
stop_times + calendar), conteggi linee/fermate, periodo servizio, editore.
Non sostituisce il validatore canonico MobilityData.

## Nella finestra anno + città

Sezione "GTFS via internet": pulsanti aprono nel browser feed ufficiale
Toscana, catalogo Mobility Database e pagina archivio Transitland, con
etichetta licenza e avviso anti-rietichettatura. Il download/validazione
vero lo fa `tools/gtfs_sources.py` (cache locale); collegare download e
import linee dentro l'exe è il passo successivo, non ancora fatto.
