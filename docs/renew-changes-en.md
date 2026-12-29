# Feditor OMSI 2 Renew changes

What this **Renew** fork adds, updated 29/12/2026: build real lines and maps without fighting a thousand tabs, without inventing data, and without the program hanging on you.

[Español argentino](cambios-renew-es-ar.md) · [English](renew-changes-en.md) · [Italiano](cambiamenti-renew-it.md)

## Year + city: honest historical lines

Enter a year and a city —2005 + Viareggio— and press Create. Honest traffic light: green when the period printed in the source includes the year, yellow for a hint only (Wayback), red for a source from another year. A current GTFS does not become 2005 by typing 2005. Two Lazzi lines are proven for Viareggio 2005. Streets come from today's OpenStreetMap: the historical year applies to proven lines and timetables.

## Link box: GTFS, PDF and NeTEx inside the app

In line search → More options there is the box “Link al gtfs.zip oppure link al .PDF degli orari completi oppure orari singola fermata oppure NeTEx (.xml/.xml.gz)”. Paste a direct gtfs.zip, a full-timetable PDF, a single-stop PDF, a NeTEx file, or an operator website with no direct PDF: Feditor crawls its timetable/line/stop pages, finds the resources, caches the download, shows operator, lines, stops, trips and period, and imports only when you press “Importa queste linee in Feditor (OK mio)”. No buttons whose only result is opening the browser. Public https only, size limits, plain-Italian errors.

## Italian NeTEx and CCISS NAP Lombardy

Feditor reads Italian-profile level-1 NeTEx (.xml/.xml.gz): operators, lines, stops, patterns, trips, passing times and calendar, converting it internally to GTFS for search and import. From the CCISS National Access Point, Lombardy Dataset 5486 (50 operators) and the direct Assets for STAR Mobility 132349, Autoguidovie 686247, ATM 191301, AddaBus 2000147 and NET Trasporti 131272 are loaded, all “read inside Feditor”. Honest limit: no shapes, routes run stop to stop.

## GTFS over the internet and Lombardy sources

Official GTFS with cache, ETag/Last-Modified, SHA-256 hash, size cap and period validation: Tuscany, Trenord, ATAC Rome, Mobility Database catalogue, dati.gov.it and more. For Milan, the direct ATM GTFS from the Comune (ds929) and AMAT. The Agenzia TPL catalogue is honestly marked: its files live on usbshare, currently down, with fallback to CCISS NeTEx and ATM GTFS. A feed that does not cover the requested year is never dressed up.

## Operators by region and z509

Pick a region and its operators load: Lombardy with 21 (STAR Mobility, Autoguidovie, AddaBus, ATM, Trenord, NET, Arriva, ASF, APAM, Linee Lecco and more, also in the zone dropdown), Tuscany, and Veneto with Dolomiti Bus. Verified links only. Line z509 is recognised as STAR Mobility Motta Visconti–Milano Famagosta M2, from 14/09/2026, 38 outbound and 36 return trips.

## Instant System, Trenord MIA and Autoguidovie stop codes

Instant System 97 is Autolinee Toscane and 110 is Autoguidovie Pavia; no verified number, no invented number. Trenord uses Mia-Platform (MIA), not Instant System: official site and open GTFS, no internal endpoints. Autoguidovie stop code of 3 letters + 3 digits for the stop PDF, plus a Real Time lot selector SE/MB/PD/CR/PV with no stored private sessions.

## Bus bays, tile guard and gentle Overpass

Better recognition of bus bays, aprons and terminals, with a wider snap retry that never invents long routes. 300 m tile guard: green up to 400, yellow up to 900 in stages, blocked above 1600, plus street/crossing/km workload checks. Gentle Overpass: at most 2 requests at once, real waits on 429/502/503/504, atomic cache.

## Merges 1.40, 1.41, 1.42 and 1.43 — updater off

Renew carries Feditor 1.40 and 1.41 (Italian BUS stops, humps, campsites; Luciano's ideas), 1.42 (update a map in place, fixed ATM Milan coordinates, Geofabrik backup, Luciano's depots and cycle paths) and 1.43 (bridges, running trains and trams, English fronts). In Renew the mandatory updater and the user counter are off by default, so an upstream release cannot overwrite the fork: enable them only with FEDITOR_RENEW_UPDATE_CHECK=1 / FEDITOR_RENEW_COUNT=1.

## Warnings and stability

A large C++/Rust warning cleanup with no suppressions: shadowing, unsafe CRT, conversions, nodiscard. When a rushed rename broke the build, it was owned, fixed and covered by tests. Goal: powerful, light and good-looking, but first it must compile and not crash. The real proof of every change is the Windows build on Ovi's PC.

## What it does not do yet

Honest limits: NeTEx without shapes (stop to stop); sites that load links only via JavaScript may hide resources — use the direct link there; proven historical timetables export as sidecars and are not yet written into every OMSI 2 timetable file automatically; new regions load gradually, verified documented sources only, no internal endpoints.
