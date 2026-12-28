# Autoguidovie palina + Real Time

- PDF palina ufficiale: `https://tools.autoguidovie.it/OrariPaline/infoOrari.aspx?p=CODICE`
- Codice palina: esattamente 3 lettere + 3 numeri, esempi PLT081/PLT082. Altri formati rifiutati prima di costruire URL.
- Recupero codice: pulsante Real Time pubblico `https://tools.autoguidovie.it/agiwebtools/realtimeMobile.aspx?lotto=SE`, senza sessione ASP.NET `(S(...))` hardcoded: il sito crea sessione nuova. Scegli "NON CONOSCO IL CODICE FERMATA", cerca località/fermata o fermate vicino alla posizione, apri fermata e leggi codice.
- Verifica 28/12/2026: notizia ufficiale Autoguidovie Real Time spiega PDF orari palina scaricabile da servizio Real Time; pagina realtime indicizzata mostra sezioni non conosco/conosco codice e fermate vicino posizione.
- Orari attuali, non prova storica. Nessuno scraping, apertura browser su click.
