# Autoguidovie palina + Real Time

- PDF palina ufficiale: `https://tools.autoguidovie.it/OrariPaline/infoOrari.aspx?p=CODICE`
- Codice palina: esattamente 3 lettere + 3 numeri, esempi PLT081/PLT082. Altri formati rifiutati prima di costruire URL.
- Lotti AGI Real Time (segnalati da Ovi 29/12/2026, codici in lettere MAIUSCOLE), selettore in finestra:
  - `SE` Sud Est
  - `MB` Monza Brianza
  - `PD` Paderno Dugnano
  - `CR` Cremona
  - `PV` Pavia
- Recupero codice: pulsanti Real Time desktop `https://tools.autoguidovie.it/agiwebtools/realtimeDesktop.aspx?lotto=XX` e mobile `https://tools.autoguidovie.it/agiwebtools/realtimeMobile.aspx?lotto=XX`, dove XX è solo uno dei codici lotto in allowlist. Nessuna sessione ASP.NET `(S(...))` hardcoded: il sito crea sessione nuova. Scegli "NON CONOSCO IL CODICE FERMATA", cerca località/fermata o fermate vicino alla posizione, apri fermata e leggi codice.
- Verifica 28/12/2026: notizia ufficiale Autoguidovie Real Time spiega PDF orari palina scaricabile da servizio Real Time; pagina realtime indicizzata mostra sezioni non conosco/conosco codice e fermate vicino posizione. Pattern desktop con parametro lotto segnalato da Ovi 29/12/2026; mobile lotto=SE già in uso.
- Orari attuali, non prova storica. Nessuno scraping, apertura browser su click.
