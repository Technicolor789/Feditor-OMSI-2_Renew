# Feditor: linea storica automatica — anno + città + Crea

Data: 28 dicembre 2026
Fork: `Technicolor789/Feditor-OMSI-2_Renew`, branch `linea-storica-2005`
Base verificata: commit `131ae4e`, Feditor 1.36, licenza AGPL-3.0.

## Cosa vuole l'utente, detto semplice

L'amico scrive **anno** (esempio `2005`), mette **città** (esempio
`Viareggio`), preme **Crea**. Il programma fa da solo la ricerca che
oggi facciamo a mano su Google, esempio:

```text
filetype:pdf Viareggio site:cttnord.it
orari viareggio filetype:pdf site:sitabus.it
```

oppure cerca nella **Wayback Machine** (web.archive.org) le pagine e i
PDF degli operatori/comune salvati in quell'anno, e crea subito le
linee storiche trovate. **Senza stressare l'utente**: niente query da
scrivere, niente PDF da cercare a mano, niente anni da indovinare.

Regola di onestà (non negoziabile): automatizziamo la **ricerca**, non
inventiamo i **dati**. Se per Viareggio 2005 nessuna fonte datata
esiste online, il programma mostra cosa ha trovato davvero (anni
vicini, libretti, carte servizi) e lo dice chiaro. Mai etichettare
"2005" una linea di un altro anno.

## UX: tre campi, un pulsante

```text
Anno:  [2005]    Città: [Viareggio]    [ Crea linee storiche ]
```

Sotto, avanzamento in parole semplici, una riga per passo:

```text
Cerco operatori di Viareggio… trovati: CTT Nord, Vaibus, Lazzi
Cerco PDF orari 2005… 12 documenti trovati, 3 dell'anno giusto
Leggo le linee… E25, E27, 21, 27, 29
Pronto: scegli una linea e genero la mappa.
```

Risultato: lista linee con semaforo fonte (sotto). L'utente sceglie
una linea verde/gialla e la mappa si genera con il motore esistente.
Se tutto è rosso, un solo messaggio chiaro + pulsante "Carica un PDF
orari" o "Disegna a mano" (OwnLine esistente). Nessun vicolo cieco.

## Pipeline automatica di ricerca fonti

### 1. Operatori noti per comune

Registro locale `operators_by_city` (JSON, estendibile dalla
community): comune → operatori storici e attuali con domini.
Esempio Viareggio (verificato a mano il 27–28 dicembre 2026):

| Operatore | Domini | Note |
|---|---|---|
| CTT Nord | `cttnord.it`, `lucca.cttnord.it`, `pisa.cttnord.it` | libretti orari, carte servizi |
| Vaibus | (sottodomini CTT) | gestore bacino Lucca/Viareggio fino al 1° nov 2021 |
| Lazzi | `lazzi.it`, `lazzibus.it` | operatore storico; nei consorzi Vaibus/Piùbus dal 2005, in CTT Nord dal 2012. Verificato 28 dic 2026: Wayback su `lazzi.it` ha PDF orari invernali 2005 (`public/documenti/orari invernali05/Viareggio Casoli 9 2005.pdf`, `Viareggio Ospedale La Culla 9 2005.pdf`, snapshot 2006-05-06), estivi 2006/2007 e inverno 2008 con Viareggio nel nome; `lazzibus.it` nessun PDF archiviato |
| SITA / sitabus | `sitabus.it` | ospita PDF di vari operatori, non solo SITA storica |
| PiùBus | `piubus.it` | gestore Empoli, utile solo come archivio documenti |
| Comune | `comune.<città>.it` (candidato da verificare) | avvisi, mappe rete, delibere |

Se il comune non è nel registro: si parte da GTFS attuali
(Mobility Database, già usato da `osm_data.hpp`) per scoprire
l'operatore di oggi, più query generiche sul nome città. Il registro
si arricchisce con le ricerche riuscite, con provenienza salvata.

### 2. Query generate automaticamente

Per ogni operatore/dominio e per l'anno chiesto, il programma genera
query tipo quelle che Ovi usa a mano:

```text
filetype:pdf <città> site:<dominio>
orari <città> filetype:pdf site:<dominio>
libretto orari <città> <anno> filetype:pdf
carta dei servizi <città> <anno> filetype:pdf
<linea> <città> orari <anno>            (se l'utente indica una linea)
```

Esecuzione: **niente scraping di Google** (vietato dai termini).
Strade lecite, in ordine:

1. **Wayback Machine CDX API** (pubblica, gratuita): elenca snapshot
   di domini operatori/comune filtrati per anno e tipo file PDF.
   È la strada principale per anni vecchi come il 2005.
2. **Indici/sitemap dei siti operatori** e loro archivi documenti,
   rispettando robots.txt e rate limit gentile (1 richiesta/sec,
   cache su disco).
3. Eventuale **search API con chiave dell'utente** (opzionale,
   mai obbligatoria): le query generate sopra vengono mostrate
   anche come link "apri su Google" per chi vuole guardare a mano.

### 3. Wayback Machine: come si cerca il 2005

CDX API, esempio per PDF CTT salvati nel 2005:

```text
https://web.archive.org/cdx/search/cdx?url=cttnord.it/*&from=2005&to=2005&filter=mimetype:application/pdf&output=json
```

Per ogni snapshot: timestamp, URL originale, URL archivio
`https://web.archive.org/web/<timestamp>/<url>`. Si scarica il PDF
dall'archivio (non dal sito vivo), si salva in cache con hash,
timestamp snapshot e URL di provenienza. Uno snapshot del 2005 prova
che quel documento esisteva nel 2005; il periodo di servizio scritto
**dentro** il documento decide il semaforo.

Limiti veri, da mostrare senza drammi: Wayback non ha salvato tutto;
molti siti operatori del 2005 non sono archiviati o i PDF non erano
online. In quel caso rosso onesto + anni vicini trovati.

Lezione Lazzi/Viareggio (idea di Ovi, verificata 28 dic 2026):
non filtrare CDX solo per anno snapshot. I PDF orari invernali 2005
di `lazzi.it` sono stati snapshot il 2006-05-06, ma cartella e nome
file dicono `orari invernali05` e `9 2005`. La ricerca deve quindi
interrogare CDX anche per URL originale contenente città/anno
(`filter=original:.*Viareggio.*`, `filter=mimetype:application/pdf`)
e leggere anno da cartella/nome/periodo nel documento. Snapshot
anno successivo = giallo finché il documento non conferma periodo;
nome/cartella 2005 + contenuto da estrarre = candidato verde 2005.

### 4. Estrazione da PDF orari/libretti/carte servizi

Per ogni PDF trovato (testo estraibile; OCR solo come ripiego
dichiarato):

- linea (numero/nome, es. `E25`, `27`), capolinea, fermate in ordine;
- orari esempio per direzione e tipo giorno;
- **periodo di validità scritto nel documento** (es. "dal 1°
  settembre", "estate 2021", titolo `LIBRETTO_ESTIVO_2021`);
- operatore scritto nel documento (distinto da quello supposto);
- incertezze marcate campo per campo, mai riempite a intuito.

I metadati PDF (data creazione) sono solo un indizio "probabile",
mai una prova: nel dataset Viareggio 2020–2021 diversi anni sono
probabili da metadati e restano marcati così.

### 5. Semaforo fonte

- **Verde — datata e dell'anno chiesto**: periodo servizio nel
  documento/feed include l'anno, linea e fermate leggibili.
  Generazione GTFS/mappa consentita, provenienza nei metadati.
- **Giallo — utile ma incerta/parziale**: anno probabile da
  metadati/snapshot, o fermate incomplete, o anno vicino.
  Generazione consentita solo come "ricostruzione" dichiarata,
  fermate da confermare su mappa (OwnLine precompilata).
- **Rosso — nessun dato di quell'anno**: niente generazione finta.
  Mostra anni trovati davvero e offre: usa anno vicino, carica PDF,
  disegna a mano.

Regola dura: verde solo con periodo servizio esplicito
(`feed_info`/`calendar` GTFS o validità scritta nel documento).
Data snapshot/download da sola non basta.

### 6. Generazione GTFS/mappa

Dalla linea estratta si costruisce un piccolo GTFS (come fa già
OwnLine, `src/routegen/own_line.hpp`): fermate geocodificate su
OpenStreetMap con conferma visiva per i nomi ambigui, percorso sulle
strade (`route_map_gen.hpp`), orari dal documento. Nei metadati
mappa e GTFS: linea, anno fonte, operatore, URL/snapshot, licenza
o "documento pubblico operatore, uso personale/modding", verdict
semaforo e note incertezza. I PDF originali **non** si ripubblicano
nel repo senza licenza chiara: si citano link e provenienza.

## Cosa esiste già nel codice (verificato)

- `include/omsi/route_map_gen.hpp`: mappa da GTFS/OpenStreetMap.
- `src/routegen/line_index.hpp`, `src/routegen/osm_data.hpp`:
  ricerca linee/feed attuali, Mobility Database.
- `src/routegen/own_line.hpp`: linea a mano salvata come GTFS.
- `src/ui/route_import_window.cpp`: finestra linea in 4 passi,
  da semplificare in anno+città+Crea per il percorso storico.

Manca: registro operatori, generatore query, client Wayback CDX,
estrattore PDF orari, semaforo, UX semplice.

## Prototipo in questo branch

`tools/historical_search.py` (Python stdlib, nessuna dipendenza):
genera le query per comune/anno/operatori noti, costruisce le URL
CDX Wayback e, con `--fetch`, interroga davvero la CDX API;
classifica le fonti col semaforo. Test in
`tests/test_historical_search.py` con fixture sintetica marcata.
È il cervello di ricerca da portare poi in C++ nella finestra linea;
intanto è usabile da riga di comando:

```bash
python3 tools/historical_search.py --city Viareggio --year 2005
python3 tools/historical_search.py --city Viareggio --year 2005 --fetch
```

## Fasi

1. **Specifica + prototipo ricerca** (questo commit): query, CDX,
   semaforo, test. Nessun cambio comportamento editor.
2. **Estrattore PDF** su libretti reali già raccolti (Viareggio
   E25/E27/E29/DD, 2016–2021) → dataset linee con semaforo.
3. **UX anno+città+Crea** nella finestra linea, avanzamento
   semplice, lista linee semaforo, generazione da verde/giallo.
4. **Porting C++** di query/CDX/registro operatori; cache e
   rate limit; link "apri su Google" come ripiego manuale.
5. **Prova reale**: Viareggio anno con fonte vera + un anno rosso
   (es. 2005 se Wayback non ha documenti) mostrato onesto.
   Solo dopo dire "funziona".

## Prova reale Viareggio 2005: Lazzi, semaforo verde da contenuto

Estratti il 28 dicembre 2026 dai due PDF Wayback `lazzi.it` (originali
**non** ripubblicati nel repo; dati estratti in
`docs/historical-lines-viareggio-2005.json`, licenza documento da
verificare):

- **Casoli–Camaiore–Ospedale Versilia–Viareggio**: contenuto PDF dice
  "in vigore dal 14/11/2005 al 30/6/2005" come stampato. La data fine
  precede l'inizio: anomalia registrata, probabile refuso per
  30/6/2006, **non corretta a intuito**. PDF creato 14/11/2005,
  snapshot 2006-05-06. Fermate Tre Scolli/Casoli/Casone/Metato/
  Lombrici/Vado/Camaiore/Ponte di Sasso/Bivio Capezzano/Capezzano FS/
  Ospedale Versilia (alcune)/Lido di Camaiore/Viareggio Marco Polo/
  p.za Mazzini/p.za D'Azeglio, alcune Darsena/Staz. FS. Esempio
  feriale Camaiore 6.14 → Viareggio D'Azeglio 6.55.
- **Viareggio–Ospedale Versilia–Camaiore–Santa Lucia–La Culla**:
  contenuto PDF dice "in vigore dal 01/9/2005 al 30/6/2006", PDF
  creato 30/08/2005, snapshot 2006-05-06. Solo feriale, 5 corse;
  esempio Viareggio Darsena 7.52 → La Culla 8.49.

Verdict: **verde 2005** per entrambe, perché il periodo di servizio
scritto dentro il documento include il 2005. Lezione confermata:
snapshot 2006 non rende rosso un libretto 2005; decide il contenuto.
