# Riquadro link GTFS / PDF orari / singola fermata (29 dicembre 2026)

Nella ricerca linee → **Más opciones**, sotto il file GTFS locale, c'è il riquadro chiesto da Ovi:

> **Link al gtfs.zip oppure link al .PDF degli orari completi oppure orari singola fermata**

## Cosa fa, dentro Feditor (niente browser come risultato)

1. Incolli un link diretto (gtfs.zip, PDF orari completi, PDF/endpoint orari singola fermata) **oppure il sito dell'operatore o del comune** (es. Autoguidovie, che non ha il PDF diretto in home) e premi **Cerca / anteprima**.
2. Link diretto zip: scaricato nella cache `.feditor/gtfs/imported/` (atomico `.part`, limite 400 MB), validato GTFS (routes/stops/trips/stop_times obbligatori), **anteprima** con azienda, linee, fermate, corse, periodo e prime linee.
3. Link diretto PDF (completi o singola fermata, anche endpoint palina senza `.pdf` nell'indirizzo tipo `OrariPaline/infoOrari.aspx?p=CODICE`): scaricato in cache (limite 50 MB, controllo `%PDF`) ed etichettato per tipo; un PDF non diventa GTFS da solo.
4. Sito senza file diretto: Feditor lo **capisce da solo** con una scansione limitata dello stesso dominio — segue le pagine **orari/linee/fermate/palina** (max 25 pagine, profondità 2, circa 45 secondi, sottodomini inclusi, login/social/scarichi irrilevanti saltati) — e classifica ciò che trova: **[gtfs.zip]**, **[PDF orari completi]**, **[PDF singola fermata]**, con etichetta, URL e numero di pagine lette. Scegli tu quale anteprimare.
5. Le linee entrano nella ricerca solo premendo **Importa queste linee in Feditor (OK mio)**.

## Sicurezza e limiti onesti

- Solo https pubblici: niente credenziali nell'URL, niente localhost/rete locale; scansione solo stesso dominio registrabile del sito incollato.
- Errori in italiano semplice: login, file non GTFS completo, troppo grande, oppure nessuna risorsa trovata nelle pagine lette (orari solo in app/dietro login → incolla il link diretto).
- Siti che caricano link solo via JavaScript possono nascondere risorse alla scansione HTML.
- Nessun endpoint interno viene inventato: si segue solo ciò che il sito linka pubblicamente, o l'URL che incolli tu.

Prova vera: build Windows di Ovi, incollare il sito Autoguidovie e verificare che trovi PDF orari/palina dentro Feditor senza apertura browser; poi un gtfs.zip diretto per anteprima + import.
