# Macchina del tempo Versilia — Feditor Renew

Anno + città (Viareggio, Torre del Lago, Camaiore, Pietrasanta, Forte dei
Marmi, Seravezza, Stazzema, Massarosa) nella finestra "Linea storica".

Regole oneste:
- Verde solo se il periodo stampato nel libretto/PDF copre l'anno chiesto.
  Provato oggi: Viareggio Lazzi 2005, due linee (sidecar JSON/CSV).
- Wayback da solo = giallo. Anno sbagliato = rosso, mai rietichettato.
- Geometria strade/case/fermate = OSM di oggi, etichettata "oggi", finché
  uno snapshot OSM datato non è provato da fonte datata. Niente strade
  moderne spacciate per storiche.
- Ere operatori: prima del 1/11/2021 Lazzi / CTT Nord-Vaibus (contesto
  CLAP/C.LU.B./VAIBUS da documentare caso per caso); dal 2021 Autolinee
  Toscane con stagioni reali (invernale/scolastico, estivo, V01, S01,
  festivo; autunno/primavera non libretti separati).
- Anti-crash invariato: fasi da 100 tile, blocco sopra 1600 tile. Versilia
  intera in una sola mappa no: una città/linea alla volta.
- Piano esportabile: `feditor_versilia_macchina_del_tempo.json`.

Non integrato dai pacchetti R1-R8 caricati (patch cumulative su v1.44,
script .ps1/.bat, modelli O3D binari): non applicati alla cieca su Renew.
Scartati per ora: area automatica fino a 1800 tile (conflitto anti-crash
1600), COU/turni/IBIS/HOF/annunci simulati, deviazioni da avvisi GTFS-RT,
calendari eventi snapshot, WAV SAPI, oggetti cantieri/vivai binari.
Servono verifica sul PC di Ovi e integrazione un pezzo alla volta.
