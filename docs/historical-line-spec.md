# Feditor: linea storica, esempio 2005

Data: 27 dicembre 2026  
Fork: `Technicolor789/Feditor-OMSI-2_Renew`  
Base verificata: commit `131ae4e`, Feditor 1.36, licenza AGPL-3.0.

## Cosa vuole Ovi, detto semplice

Nel programma scrivo:

- comune o municipio, esempio Pioltello;
- linea, esempio una vecchia linea;
- anno, esempio **2005**.

Il programma cerca la vecchia linea e crea la mappa OMSI 2 di quella linea.

Funzionante vuol dire: **non inventa**. Se trova dati veri del 2005, genera. Se non li trova, lo dice chiaro e mi guida a ricostruirla da fonti vere.

## Cosa ho verificato nel codice

- `include/omsi/route_map_gen.hpp`: genera mappa da linea reale, da OpenStreetMap o da file GTFS; strade, edifici, fermate, orari e file OMSI 2.
- `src/routegen/line_index.hpp`: cerca linee di un paese per numero/parole, legge piccole tabelle GTFS delle aziende e tiene indice su disco; se nessuno pubblica la linea, prova OpenStreetMap.
- `src/ui/route_import_window.cpp`: finestra “mappa da una linea” in 4 passi: paese, linea, cosa generare, nome/servizio.
- `src/routegen/own_line.hpp`: “Armá tu línea”, linea disegnata a mano sulle strade e salvata come piccolo GTFS. Questo è già il percorso manuale giusto per una storica senza archivio.
- `src/routegen/gtfs_times.hpp`: orari GTFS con periodo `from/to`; utile per controllare se un feed copre davvero l'anno chiesto.
- `src/routegen/osm_data.hpp`: ricerca città, linee OSM, feed GTFS Mobility Database, varianti linea, fermate e percorso.

Conclusione: il motore mappa c'è già. Manca il pezzo **anno + prova della data + scelta fonte storica**.

## Verità sui dati storici

1. **GTFS attuale**: linea di oggi. Non diventa 2005 solo perché scriviamo 2005.
2. **Archivio GTFS datato**: copie vecchie di un feed, con data download e periodo servizio. Mobility Database permette versioni storiche di feed GTFS Schedule **dopo 8 febbraio 2024**; quindi non risolve da solo il 2005.
3. **OpenStreetMap history / Overpass attic**: mostra come era mappato OSM in una data, ma Overpass attic non torna prima del **2012** per cambio licenza. Inoltre “non mappato nel 2005” non vuol dire “non esisteva nel 2005”. OSM è nato nel 2004 e nel 2005 era piccolissimo.
4. **OpenHistoricalMap**: progetto storico separato; utile solo se quella linea/area è stata mappata lì con fonti.
5. **Fonti cartacee/digitali**: orari vecchi, mappe rete, PDF azienda/comune, foto fermate, libri, archivi locali. Con queste, Feditor deve guidare disegno manuale su strade attuali o su tracciato corretto dall'utente, salvando fonte e incertezza.

Per Pioltello/Milano 2005 non ho verificato un archivio GTFS 2005 pronto. Non promettere “premi 2005 e nasce la mappa” finché una fonte 2005 non è trovata e controllata.

## Design implementabile

### Nuovo input nella finestra linea

Aggiungere, senza rompere i 4 passi attuali:

- Campo **Comune/municipio** (testo, con disambiguazione città già presente in `find_cities`).
- Campo **Linea** (già presente).
- Campo **Anno** opzionale: vuoto = oggi; esempio `2005`.
- Pulsante **Cerca fonti storiche** quando anno è nel passato.

Risultato non è subito “genera”, ma una lista fonti con semaforo:

- **Verde — dati datati verificati**: feed/archivio il cui periodo servizio include l'anno, linea trovata, licenza nota. Generazione consentita.
- **Giallo — ricostruzione guidata**: fonte storica parziale (orario/mappa/foto) o linea attuale simile. Si apre OwnLine con punti/fermate da confermare a mano; mappa marcata “ricostruzione”.
- **Rosso — nessun dato di quell'anno**: messaggio chiaro, niente generazione finta. Opzioni: carica GTFS/PDF/foto, disegna a mano, usa linea attuale sapendo che è attuale.

### Modello dati nuovo

Nuovo header proposto `src/routegen/historical_line.hpp`:

```cpp
struct HistoricalQuery {
    std::string municipality; // "Pioltello"
    std::string line;         // numero/nome
    int year = 0;             // 0 = oggi, 2005 = storico
    std::string cc;           // "IT"
};

enum class SourceKind {
    CurrentGtfs,        // oggi, mai etichettato storico
    ArchivedGtfs,       // copia datata di feed
    OsmAttic,           // OSM come mappato allora, >= 2012 in pratica
    OpenHistoricalMap,  // solo se presente e con fonti
    UserGtfs,           // zip caricato dall'utente
    ManualDocument      // orario/mappa/foto/libro
};

enum class HistoricalVerdict {
    VerifiedForYear,    // periodo servizio include anno
    PartialReconstruct, // fonte utile ma incompleta
    WrongYear,          // fonte vera ma di altro anno
    NotFound
};

struct HistoricalSource {
    SourceKind kind;
    HistoricalVerdict verdict;
    std::string provider;
    std::string title;
    std::string url_or_path;
    std::string license;
    std::string service_from; // YYYYMMDD, "" se ignoto
    std::string service_to;
    std::string downloaded_on;
    std::string evidence;     // perché crediamo alla data
    std::vector<LineVariant> variants; // solo se linea trovata davvero
};
```

Regola dura: `VerifiedForYear` solo se `service_from <= anno <= service_to` da `feed_info.txt` e/o `calendar.txt`/`calendar_dates.txt`, oppure documento datato esplicito. Data download da sola non basta.

### Flusso

1. Utente: comune + linea + anno.
2. Feditor cerca feed attuali del comune per capire azienda/rete di oggi.
3. Per ogni feed, cerca versioni archiviate (Mobility Database, Transitland se disponibile, sito azienda/open data) e legge date servizio senza scaricare tutto quando possibile.
4. Se anno >= 2012, prova anche OSM attic/relazione storica; se anno < 2012, spiega limite e non finge.
5. Mostra fonti con anno reale, licenza e prova.
6. Verde: passa `LineVariant` esistenti a `Options` e genera come oggi, aggiungendo nel nome/descrizione mappa: linea, anno fonte, provider, licenza.
7. Giallo/rosso: apre OwnLine precompilata solo con ciò che è noto (comune, numero linea, anno nel nome), utente clicca percorso/fermate da fonte; campo obbligatorio “fonte” e “cosa è incerto”.
8. Salvataggio: nel GTFS OwnLine e nei metadati mappa scrivere provenienza, anno dichiarato, verdict e note. Mai chiamare “2005” una linea attuale.

### Test obbligatori

- Feed sintetico etichettato test con servizio 2005: verdict verde, generazione percorso/fermate.
- Feed attuale 2026 chiesto come 2005: verdict rosso/giallo, generazione storica bloccata.
- Feed senza date: mai verde.
- Anno 2005: OSM attic non proposto come prova.
- Linea non trovata nel feed datato: rosso, niente mappa inventata.
- OwnLine storica: fonte e incertezza salvate e rilette.

## Fasi

**Fase 1 — specifica e guardia anti-invenzione**  
Documento nel fork su branch separato, modello dati e regole verdict. Nessun cambio comportamento.

**Fase 2 — anno nella UI + controllo date GTFS**  
Campo anno, lettura `feed_info/calendar`, semaforo fonti per feed caricati/archiviati noti. Test con fixture sintetica chiaramente marcata.

**Fase 3 — archivi**  
Mobility Database historical versions e Transitland/azienda dove licenza e API lo permettono; cache con data e licenza.

**Fase 4 — ricostruzione guidata**  
OwnLine storica con fonte, note incertezza, import punti/fermate da documento inseriti a mano; eventuale OpenHistoricalMap solo dopo verifica copertura/licenza.

**Fase 5 — prova reale Italia**  
Una linea e un anno con fonte vera trovata insieme a Ovi; foto/FPS/errori su RX 550; solo dopo dire “funziona”.

## Prima modifica preparata

Branch proposto: `linea-storica-2005`  
File proposto nel fork: `docs/historical-line-spec.md`  
Contenuto: questa specifica in forma tecnica, senza codice eseguibile e senza dati storici inventati.

Se GitHub MCP write viene approvato, commit su quel branch. Se non viene approvato, resta questa paginetta locale e il testo va incollato nel fork a mano.
