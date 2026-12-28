# Overpass gentile (28 dicembre 2026)

Log Ovi: mirror Overpass con `WinHttpSendRequest failed`, 504 Gateway Timeout,
"left alone for 10 s", anteprima 676 tile con strade che crescono a pezzi.
Causa: 16 tile/query, 3 download insieme, e i server in "riposo" venivano
richiamati subito lo stesso (il riposo era solo una penalità di scelta).

Fix:
- Massimo **2 richieste Overpass insieme** in tutto il programma (gate globale),
  anche per la ricerca rapida (prima ne partivano 3 in gara).
- Server in riposo **non viene chiesto**: si aspetta la fine del primo riposo,
  con log italiano "aspetto N s senza chiedere niente".
- Riposi veri per tipo di errore: 504/502/503 = 90 s, 429 = almeno 60 s o
  Retry-After, connessione caduta = 45 s.
- Backoff tra giri: 4 s, 8 s, 16 s... tetto 60 s, con jitter, log italiano.
- Query più piccole: anteprima 16→**8 tile/query**, generazione 6→**3 box/query**,
  download paralleli 3→2. Più query piccole, meno timeout, cache riusata.
- Cache scritta atomica (`.part` + rename): niente file cache a metà che
  avvelenano i giri dopo. La cache esistente resta valida e viene riusata:
  riaprire la stessa zona non richiede di nuovo i mirror.

Onestà: se tutti i mirror sono giù, ora Feditor aspetta invece di martellare:
l'anteprima può metterci più tempo, ma le strade già in cache restano e il
log dice in italiano cosa sta aspettando. Build Windows da verificare sul PC.
