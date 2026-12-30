# Mappa storica con dati veri + PDF orari (storici e non)

Regola (Ovi, 30/12/2026): la mappa si genera **con i dati storici veri**.
Verde solo se il **periodo stampato nel PDF** copre l'anno scelto;
Wayback/nome file da soli = giallo; periodo stampato di un altro anno =
rosso, mai rietichettato. Geometria OSM di oggi, etichettata oggi.

## Toscana 2005
- Versilia/Lucca 2005: **VaiBus (CLAP confluita + Lazzi + C.LU.B.)**,
  Lazzi firma gli orari. CLAP azienda a sé fino al 2004; CTT Nord nasce
  2012; Autolinee Toscane dal 1/11/2021: nessuno dei due compare nel 2005.
- Altri bacini 2005: predecessori (ATAF, CPT, CAP, BluBus/COPIT,
  Tiemme/Etruria, SITA...), anni esatti provati dal PDF.
- Viareggio 2005 verde provato: 2 linee Lazzi con fermate in ordine,
  esempi orari, periodi stampati (14/11/2005 al 30/6/2005 anomalia come
  stampata; 01/09/2005-30/06/2006) e fonti PDF Wayback visibili.

## Generazione
"Crea mappa anno YYYY" (verde) prepara la generazione vera: area città,
linee moderne vicine e orari GTFS moderni **spenti**, aziende d'epoca e
sidecar orari provati (`feditor_historical_YYYY.json` + `_stops.csv`)
scritti dal generatore nella cartella mappa e in `TTData`, accanto ai
file timetable OMSI. Giallo: solo piano/fonti, nessuna mappa storica
inventata. Anti-crash invariato (fasi 100 tile, blocco >1600).

## Lettura/import PDF (storici e moderni)
- Estrazione testo: stream FlateDecode e non compressi, stringhe
  letterali ed esadecimali (UTF-16BE con/senza BOM), escape ottali,
  WinAnsi (à/è...), salti riga Td/TD/T*.
- Fatti estratti (`include/omsi/pdf_timetable.hpp`): periodo stampato
  (date numeriche e con mese in italiano, anche spezzate "14 / 11 / 2005",
  anomalia fine<inizio segnalata e non corretta a intuito), operatore,
  righe orari (fermata + orari HH:MM/HH.MM), codici linea.
- Anteprima mostra periodo stampato o "non trovato: giallo"; sidecar
  `.txt/.json` in cache contiene operatore, periodo, anni, anomalia,
  righe orari, codici, orari e la regola verde/giallo/rosso.
- Limite onesto: PDF scansionato senza testo resta sidecar vuoto
  dichiarato; un PDF non diventa GTFS da solo, nessuna linea inventata.
