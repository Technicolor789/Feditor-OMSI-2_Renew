# Feditor Toscana: anno + città + Crea

Obiettivo: l'amico scrive anno e città toscana, preme Crea, il programma
cerca da solo. Nessuna linea inventata: verde solo con periodo di
servizio stampato nel documento che include l'anno chiesto.

## Città nel registro operatori

Firenze, Prato, Pistoia, Pisa, Livorno, Lucca, Viareggio, Massa,
Carrara, Siena, Arezzo, Grosseto, Empoli.

Per ogni città il registro (`tools/historical_search.py`) contiene
operatore attuale (Autolinee Toscane, gestore unico dal 1° novembre
2021) e predecessori/consorzi con domini archivio: ATAF, CAP, BluBus/
COPIT, CTT Nord (sottodomini Lucca/Pisa/Livorno/Massa-Carrara), Vaibus,
Lazzi, SITA/sitabus, PiùBus, Siena Mobilità, Etruria Mobilità, Tiemme,
Autolinee Chianti Valdarno, Autolinee Mugello Valdisieve. Un dominio
nel registro è un obiettivo di ricerca, non prova che una linea di
quell'anno esista.

## Pipeline

1. Query generate: `filetype:pdf <città> site:<dominio>` e varianti.
2. Wayback CDX: finestra snapshot anno-1…anno+2, filtro PDF e nome
   città nell'URL originale (lezione Lazzi: libretto 2005, snapshot
   2006). Deduplica per digest/URL.
3. Estrattore testo PDF (`tools/timetable_extract.py`, input testo da
   `pdftotext -layout`, mai PDF originali ripubblicati): periodo
   stampato esattamente come stampato (anomalie segnalate, non
   corrette), linea, operatore stampato, fermate candidate con orario.
4. Semaforo: verde = periodo stampato include anno + linea/fermate;
   giallo = anno solo in titolo/nome file o anno vicino reale;
   rosso = nessun dato di quell'anno, mai rietichettare.
5. UX: avanzamento in italiano semplice (`progress` nel JSON), lista
   linee verde/giallo da scegliere, generazione mappa da verde/giallo
   dichiarato.

## Prova già verde

Viareggio 2005 Lazzi: due linee verdi da contenuto, dati in
`docs/historical-lines-viareggio-2005.json`, originali non ripubblicati.

## Manca ancora

Finestra C++ anno+città+Crea, download/cache PDF con hash, geocodifica
fermate con conferma visiva, generazione GTFS/mappa dalla linea scelta.
Eseguibile Windows: workflow da creare a mano su GitHub web
(`docs/build-exe-windows.md`), l'app non ha permesso workflows.
