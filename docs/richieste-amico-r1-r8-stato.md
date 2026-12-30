# Richieste amico e kit R1–R8: stato onesto in Renew (30/12/2026)

## Già presenti in Renew (verificato su commit/file, branch linea-storica-2005)
- Exe compilato nostro Renew: workflow GitHub Actions `build-windows.yml`
  caricato da Ovi, artifact `Feditor-windows-exe`; updater e contatore
  spenti di default in Renew.
- Strade adiacenti in generazione con tetti anti-crash (6000 run /
  30000 segmenti adiacenti, coda 20k); strade della linea mai tagliate;
  soglie anti-crash invariate (blocco sopra 1600 tile).
- Schermata creazione mappa fissa dentro lo schermo (NoResize/NoMove,
  pannelli proporzionali, "Generar mapa" non spinto fuori).
- Bottone "Suono: ON (disattiva) / OFF (riaccendi)" in anteprima.
- Lettore PDF orari: stringhe hex, orari italiani `05.55`, codici
  numerici (175/176/965); il PDF non diventa GTFS da solo.
- Toscana: stagioni reali Autolinee Toscane (invernale/scolastico,
  estivo, vacanziero, festivo; autunno/primavera non sono libretti
  separati), predecessori CTT Nord/Lazzi e altri, semaforo verde solo
  con periodo stampato nella fonte.
- Versilia macchina del tempo anno+città: 8 città versiliesi, ere
  Lazzi/CTT Nord pre-2021 e AT dal 2021, verde solo provato
  (Viareggio Lazzi 2005), geometria OSM di oggi etichettata oggi.

## Integrato ora dal kit R8 (un pezzo sicuro, isolato)
- `include/omsi/ibis_announce.hpp`: macchina a stati annunci IBIS
  (prossima fermata ≤150 m, arrivo ≤15 m con porte aperte, prossima
  partenza al capolinea), riscritta pulita senza dipendenze, senza
  SAPI/PowerShell e senza codici ufficiali inventati.
  Limite onesto: è il contratto per un futuro aggancio telemetria bus,
  non è ancora collegata al gameplay OMSI.

## Non ancora integrati (uno alla volta, con verifica sul PC di Ovi)
- R3/R4: area automatica corridoio+depositi (il kit usa 1800 tile:
  in Renew resta il tetto anti-crash 1600 voluto da Ovi), eventi/
  Carnevale e deviazioni da avvisi GTFS-RT AT.
- R5: logistica/SEA/rioni/stalli bus e oggetti O3D procedurali.
- R6: scenari di servizio e centrale operativa simulata (COU).
- R7: turni macchina/autista, AVM CSV, annunci WAV via SAPI.
- R8 resto: HOF per deposito, codici IBIS CSV, WAV fermate/Loquendo.
- Versilia Cantieri/Vivai: modelli O3D binari, non caricati alla cieca.

Regola: le patch R1–R8 sono cumulative su v1.44 ufficiale, base diversa
da Renew; si integra un pezzo alla volta riscrivendolo pulito, mai
applicando patch/script/binari alla cieca.
