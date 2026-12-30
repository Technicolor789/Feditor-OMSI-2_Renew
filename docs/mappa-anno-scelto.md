# Mappa in base all'anno scelto (Renew, 2026-12-30)

- Wizard linea: campo **Anno mappa** + bottone **Crea mappa anno YYYY**
  sotto il bottone Macchina del tempo. Apre la finestra storica con
  città della zona e anno già scelto, risultati subito visibili.
- Finestra storica: sezione **Percorsi e aziende dell'anno scelto** e
  bottone **Crea mappa anno YYYY**. Il bottone esporta il piano JSON
  `feditor_mappa_<citta>_<anno>.json` (verdetto, aziende dell'anno,
  percorsi provati, fonti, guardia tile) e apre il wizard di
  generazione linea. Geometria OSM di oggi, etichettata come oggi.
- Aziende secondo l'anno: Versilia/Lucca CLAP+Lazzi 1969–2004,
  VaiBus (CLAP+Lazzi+C.LU.B.) 2005–2011, CTT Nord/VaiBus 2012–2021,
  transizione 2021, Autolinee Toscane dal 1/11/2021. Altri bacini
  Toscana: predecessori prima del 2021, Autolinee Toscane dopo; anni
  esatti dei predecessori provati dal PDF, mai inventati. I bottoni
  Wayback mostrano solo aziende plausibili in quell'anno.
- Percorsi secondo l'anno, semaforo onesto: **verde** solo periodo
  stampato nel PDF che copre l'anno (Viareggio Lazzi 2005, due linee
  provate); **giallo** era giusta ma percorsi da provare con PDF
  datati (Wayback da solo è giallo); **rosso** anno futuro o era non
  documentata, bottone crea disabilitato. GTFS moderno mai
  rietichettato come anno storico.
- Anti-crash invariato: fasi da 100 tile, blocco sopra 1600 tile.

Esempio Viareggio 2007: aziende VaiBus (CLAP + Lazzi + C.LU.B.).
CLAP è azienda a sé fino al 2004; dal 2005 confluisce in VaiBus.
Lazzi è presente nel 2007 (firma gli orari 2005 provati, chiude
2012). CTT Nord non esiste ancora (2012), Autolinee Toscane nemmeno
(2021): non vengono mostrate per il 2007. Percorsi 2007: giallo
finché un PDF con periodo stampato 2007 non li prova.

Filtro lista wizard (screenshot Viareggio 2007): con **Anno mappa**
nel passato la lista sotto non è più quella moderna. Niente
Autolinee Toscane Urbano Viareggio 21/25/27/29/31/33/35 travestite
da 2007 e niente conteggio aziende moderne: si vedono aziende
dell'anno (2007: VaiBus/Lazzi) e percorsi solo se provati da PDF
epoca con periodo stampato che copre l'anno (verde); senza PDF
provato, giallo onesto e nessun percorso inventato. Con anno
corrente la lista moderna torna normale.
