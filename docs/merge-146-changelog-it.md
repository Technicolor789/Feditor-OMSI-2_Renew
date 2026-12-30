# Feditor 1.46 in Renew — changelog italiano (30 dicembre 2026)

Verifica upstream `FelixAyram/Feditor-OMSI-2`:

- **1.45 non è mai uscita**: commit 29 dicembre 2026, poi revert
  "Revert Feditor 1.45: not released yet", nessuna release/tag v1.45
  (404). Il suo contenuto è confluito in 1.46.
- **1.46 rilasciata** 30 dicembre 2026 12:25 UTC, tag `v1.46` =
  commit `cd5811638eb9096490023c17f8bf669156d0545d`.
- Merge in Renew branch `linea-storica-2005` sopra HEAD `5429c4c`
  (Toscana vecchia), base upstream v1.44: 114 file testuali
  (21 nuovi, 50 puliti, 43 a tre vie, conflitti risolti a mano).
  `assets/ui/news/proton.jpg` è binario: non caricabile via snapshot
  testuale, la card novità Proton può mancare di immagine.

## Novità 1.46 (dalle note ufficiali)

- **Mappe Proton Bus**: portare una mappa OMSI 2 in Proton Bus
  (linee, fermate, gente, minimapa) e viceversa. La mappa resta
  dell'autore: pubblicarla richiede il suo permesso.
- **Altezze ed edifici misurati**: dove il paese li pubblica, modelli
  cittadini aperti (Giappone, Germania, Paesi Bassi, Belgio, Svizzera,
  São Paulo, Buenos Aires e altri), CityGML propri, facciate reali
  LOD2 dove esistono; altezze precise Mapterhorn dove ci sono.
- **Linee di altri anni** upstream: storia OpenStreetMap,
  OpenHistoricalMap, vecchi GTFS. Prima del 2012, come il 2007, ce ne
  sono pochissime: in Renew resta la nostra regola più severa, verde
  solo periodo stampato nel PDF epoca (Toscana vecchia inclusa).
- **Hong Kong**: traffico a sinistra, altezze, dati e fermate propri,
  pacchetti spline/oggetti propri.
- **Unione mappe lontane** non fallisce più.
- **Più vita in strada**: più gente, bici/moto che lasciano passare,
  traffico che frena per girare; AI alle fermate mette il freno
  fermata e segnala le fermate saltate.
- **Il tuo bus**: riparabile dopo un incidente, gomme che suonano
  secondo il fondo.
- **Messaggio all'avvio**: Feditor è gratis, consigliarlo aiuta,
  donare se si può; si chiude con un clic. Prime zone possono
  scaricare file grandi (Buenos Aires, Tokyo, Baviera), salvati su PC.
- Correzioni issue upstream #2, #4, #5, #6.

## Preservato in Renew

- Updater obbligatorio e contatore utenti **spenti di default**
  (`FEDITOR_RENEW_UPDATE_CHECK=1` / `FEDITOR_RENEW_COUNT=1` per
  riaccenderli; lo zip upstream sovrascriverebbe Renew).
- Macchina del tempo anno+città, semaforo periodo stampato, Toscana
  vecchia Lazzi/VaiBus, GTFS/NeTEx/PDF dentro l'app, rettangolo PDF,
  Lombardia/CCISS, guardia tile anti-crash 1600/fasi 100, piazzali Q,
  varianti reali 175/176 (Binasco fermata, non capolinea inventato).
- Versione mostrata: 1.46.

Verifica: test statico merge 10/10 locale, nessuna compilazione MSVC
nell'ambiente Muse. Prova decisiva: pull+build sul PC di Ovi o
GitHub Actions, poi schermo.
