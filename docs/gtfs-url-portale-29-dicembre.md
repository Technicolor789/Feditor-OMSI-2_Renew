# Riquadro URL GTFS / portale PDF orari (29 dicembre 2026)

Nella ricerca linee → **Más opciones**, sotto il file GTFS locale, c'è il riquadro chiesto da Ovi:

> **Inserire URL dello .zip GTFS oppure portale orari dei PDF completi**

## Cosa fa, dentro Feditor (niente browser come risultato)

1. Incolli un URL **https** del portale ufficiale dell'operatore o del comune, oppure l'URL diretto di uno `.zip` GTFS statico, e premi **Cerca / anteprima**.
2. Se è uno zip diretto (o il portale serve direttamente il file): Feditor lo scarica nella cache `.feditor/gtfs/imported/` (download atomico `.part`, limite 400 MB), lo valida come GTFS (routes/stops/trips/stop_times obbligatori) e mostra **anteprima**: azienda, numero linee, fermate, corse, periodo del feed e prime linee.
3. Se è una pagina portale: Feditor la legge e cerca dentro i link **.zip GTFS** e **PDF orari completi**, li elenca con etichetta e URL; scegli tu quale scaricare/anteprimare.
4. I PDF orari vengono scaricati in cache (limite 50 MB, controllo `%PDF`) e mostrati; un PDF non diventa GTFS da solo, per creare linee serve lo zip GTFS.
5. Le linee entrano nella ricerca solo premendo **Importa queste linee in Feditor (OK mio)**: da lì la ricerca linee usa il finder GTFS proprio esistente.

## Sicurezza e limiti onesti

- Solo https pubblici: niente credenziali nell'URL, niente localhost/rete locale.
- Errori in italiano semplice se il portale chiede login, il file non è GTFS completo o è troppo grande.
- Portali che caricano i link solo via JavaScript possono non mostrare risorse: in quel caso incolla l'URL diretto dello zip.
- Nessun endpoint interno/non documentato viene usato: solo l'URL che incolli tu.

Prova vera: build Windows di Ovi, incollare un portale open data con GTFS zip e verificare anteprima + import senza apertura browser.
