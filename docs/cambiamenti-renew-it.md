# Cambiamenti di Feditor OMSI 2 Renew

Cosa aggiunge questo fork **Renew**, aggiornato al 29/12/2026: costruire linee e mappe reali senza litigare con mille schede, senza inventare dati e senza che il programma si blocchi.

[Español argentino](cambios-renew-es-ar.md) · [English](renew-changes-en.md) · [Italiano](cambiamenti-renew-it.md)

## Anno + città: linee storiche oneste

Scrivi anno e città —2005 + Viareggio— e premi Crea. Semaforo onesto: verde se il periodo stampato nella fonte include l'anno, giallo se c'è solo una pista (Wayback), rosso se la fonte è di un altro anno. Un GTFS attuale non diventa 2005 scrivendo 2005. Per Viareggio 2005 sono provate due linee Lazzi. Le strade sono OpenStreetMap di oggi: l'anno storico vale per linee e orari provati.

## Riquadro link: GTFS, PDF e NeTEx dentro l'app

In ricerca linee → Más opciones c'è il riquadro «Link al gtfs.zip oppure link al .PDF degli orari completi oppure orari singola fermata oppure NeTEx (.xml/.xml.gz)». Incolli un gtfs.zip diretto, un PDF orari completi, un PDF singola fermata, un NeTEx o il sito di un operatore senza PDF diretto: Feditor gira le sue pagine orari/linee/fermate, trova le risorse, scarica in cache, mostra azienda, linee, fermate, corse e periodo, e importa solo col pulsante «Importa queste linee in Feditor (OK mio)». Niente bottoni che aprono solo il browser come risultato. Solo https pubblici, limiti di dimensione, errori in italiano semplice.

## NeTEx italiano e CCISS NAP Lombardia

Feditor legge NeTEx profilo italiano livello 1 (.xml/.xml.gz): operatori, linee, fermate, pattern, corse, orari di passaggio e calendario, convertendolo dentro in GTFS interno per cercare e importare. Dal National Access Point CCISS sono caricati il Dataset 5486 Lombardia (50 operatori) e gli Asset diretti STAR Mobility 132349, Autoguidovie 686247, ATM 191301, AddaBus 2000147 e NET Trasporti 131272, tutti «leggi dentro Feditor». Limite onesto: niente shapes, percorso fermata-fermata.

## GTFS via internet e fonti Lombardia

GTFS ufficiali con cache, ETag/Last-Modified, hash SHA-256, tetto dimensione e validazione periodo: Toscana, Trenord, ATAC Roma, catalogo Mobility Database, dati.gov.it e altro. Per Milano, GTFS ATM diretto Comune (ds929) e AMAT. Catalogo Agenzia TPL segnato onesto: file su usbshare, oggi KO, fallback CCISS NeTEx e GTFS ATM. Un feed che non copre l'anno chiesto non viene truccato.

## Operatori per regione e z509

Scegli la regione e si caricano gli operatori: Lombardia con 21 (STAR Mobility, Autoguidovie, AddaBus, ATM, Trenord, NET, Arriva, ASF, APAM, Linee Lecco e altri, anche nel dropdown zone), Toscana e Veneto con Dolomiti Bus. Solo link verificati. La z509 è riconosciuta STAR Mobility Motta Visconti–Milano Famagosta M2, dal 14/09/2026, 38 corse andata e 36 ritorno.

## Instant System, Trenord MIA e paline Autoguidovie

Instant System 97 è Autolinee Toscane e 110 è Autoguidovie Pavia; nessun numero verificato, nessun numero inventato. Trenord usa Mia-Platform (MIA), non Instant System: sito ufficiale e GTFS aperto, niente endpoint interni. Codice palina Autoguidovie 3 lettere + 3 numeri per il PDF fermata, e selettore lotto Real Time SE/MB/PD/CR/PV senza sessioni private salvate.

## Piazzole bus, guardia tile e Overpass gentile

Miglior riconoscimento di piazzole, stalli e capolinea bus, con riprova di aggancio più lontano senza inventare percorsi. Guardia tile 300 m: verde fino a 400, giallo fino a 900 a fasi, blocco sopra 1600, più controllo strade/incroci/km. Overpass gentile: massimo 2 richieste insieme, attese vere su 429/502/503/504, cache atomica.

## Merge 1.40, 1.41, 1.42 e 1.43 — updater spento

Renew porta Feditor 1.40 e 1.41 (fermate italiane BUS, dossi, campeggi; idee di Luciano), 1.42 (aggiornare mappa sul posto, coordinate ATM Milano corrette, backup Geofabrik, depositi e piste ciclabili di Luciano) e 1.43 (ponti, treni e tram circolanti, facciate inglesi). In Renew updater obbligatorio e contatore utenti sono spenti di default, così una release upstream non sovrascrive il fork: si accendono solo con FEDITOR_RENEW_UPDATE_CHECK=1 / FEDITOR_RENEW_COUNT=1.

## Warning e stabilità

Grande pulizia warning C++/Rust senza soppressioni: shadowing, CRT insicuro, conversioni, nodiscard. Quando una rinomina affrettata ha rotto la build, è stato riconosciuto, corretto e coperto da test. Obiettivo: potente, leggero e figo, ma prima compila e non cade. La prova vera di ogni cambio è la build Windows sul PC di Ovi.

## Cosa non fa ancora

Limiti onesti: NeTEx senza shapes (fermata-fermata); siti che caricano link solo via JavaScript possono nascondere risorse, lì serve link diretto; orari storici provati esportati come sidecar e non ancora scritti da soli in tutti i file timetable OMSI 2; nuove regioni caricate poco a poco, solo fonti verificate e documentate, niente endpoint interni.
