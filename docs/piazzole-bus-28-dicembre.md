# Piazzole bus / capolinea scuole — 28 dicembre 2026

Caso: linea **965 → Via Milano (scuole) (Pioltello)**, IIS Niccolò Machiavelli.
Anteprima: 387 tile, 384,4 km di strade, 1485 incroci, ma la linea dava
«impossibile posizionarlo sulle strade».

## Perché

1. L'anteprima scaricava da Overpass solo le `highway=service` senza tag
   `service` o con tag bus/psv. Una piazzola bus è spesso
   `highway=service` + `service=parking_aisle|driveway|alley`, senza tag bus:
   non veniva scaricata, quindi il percorso GTFS non aveva strade su cui
   agganciarsi al capolinea.
2. `drivable()` scartava ogni way con `area=yes`: una piazzola mappata come
   area (o `area:highway=service`, o platform) non contava come strada.
3. Lo snap del percorso GTFS accettava strade entro 45 m dai punti del
   percorso: in una piazzola il percorso finisce a decine di metri dalla
   mezzeria della carreggiata.

## Fix

- `route_preview.cpp`: la query strade scarica **tutte** le
  `highway=service`, più `public_transport=platform`, `amenity=bus_station`
  e `area:highway=service|busway` firmate bus/psv/platform. Le corsie dei
  parcheggi restano fuori dalle strade disegnate (`wanted_way`), ma il
  matcher le vede e le fa pagare di più. Cache anteprima `s1` → `s2`, così
  i file vecchi senza piazzole non vengono riusati.
- `route_preview.cpp` `Work::match()`: se il percorso GTFS non si aggancia,
  riprova **dalle fermate** (`way_by_stops`, snap fermata→strada entro
  130 m) e posa quel percorso sulle strade. Log italiano con l'esito.
  Nessun percorso lungo inventato: solo fermate e strade vere.
- `match_shape.cpp`: snap stretto 45 m come prima; solo i punti che
  resterebbero senza strada riprovano entro **90 m**, con costo maggiore.
  Log italiano: punti recuperati / punti senza strada / totale.
- `graph.cpp` `drivable()`: un'area conta come strada solo se è firmata per
  i bus (bus/psv designated/yes, platform, stop_area, bus_station),
  inclusa `area:highway=service|busway|residential|unclassified`.

## Limiti onesti

- Se in OSM la piazzola non è disegnata affatto (né service, né area, né
  platform), il fallback aggancia la fermata alla strada vicina entro
  130 m: il bus arriva in Via Milano, non dentro la piazzola.
- Scaricare tutte le service roads rende le query Overpass un po' più
  pesanti; restano i limiti gentili (max 2 richieste, riposo server).
- Prova vera: build Windows di Ovi e stessa linea 965.
