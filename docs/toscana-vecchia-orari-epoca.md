# Toscana vecchia: orari epoca di esempio (30 dicembre 2026)

Pacchetto di Ovi `toscana_vecchia.zip`: 26 PDF di orari, ispezionati in
sandbox (nessun binario eseguito). Nel repo entrano solo fatti:
nome linea, azienda stampata nel PDF, periodo di servizio stampato,
nome file sorgente. Gli originali NON sono ripubblicati (nessuna
licenza nel pacchetto): fermate complete e orari restano nelle copie
locali di Ovi ed entrano in Feditor col lettore/import PDF, dove il
periodo stampato decide il semaforo e l'import sidecar chiede il suo OK.

## Verdi: periodo stampato copre l'anno

- Lazzi (VaiBus), `in vigore dal 01/9/2005 al 30/6/2006`, sito lazzi.it:
  Bagni di Lucca-Ceccarello/Montefegatesi/Monti di Villa/Tana a Termini,
  Lucca-Bagni di Lucca/Camaiore/Cima Fiano/Piazza di Brancoli,
  Firenze-Lucca-Viareggio-Marina di Carrara,
  Firenze-Pistoia-Montecatini-Traversagna-Lucca.
- Lazzi: Aeroporto-Pisa-Lucca 30/3/2005-30/6/2005;
  Firenze-Traversagna-Lucca 13/3/2006-30/6/2006 e 01/9/2006-30/6/2007;
  Lucca-Pisa-Aeroporto estate 2006 e 01/9/2006-30/6/2007.
- Lazzi: Firenze-Lucca DD-Viareggio-Marina di Carrara 01/7/2007-31/8/2007.
- VaiBus (vaibus.it): Pietrasanta-Viareggio-Pisa-Aeroporto
  01/9/2007-30/6/2008.

Quindi Viareggio 2007 ora è VERDE con percorsi provati (Firenze-Lucca
DD-Viareggio estate 2007 Lazzi + Pietrasanta-Viareggio-Pisa VaiBus
dal settembre 2007), aziende VaiBus/Lazzi, niente CTT Nord né
Autolinee Toscane. Lucca/Firenze/Pisa/Bagni di Lucca 2005 verdi Lazzi.

## Gialli: nessun anno stampato, mai assegnati a un anno

- `33.pdf` Linea Cimiteri Viareggio C233, validi 1 settembre-31 luglio.
- `DD_Lucca-Firenze.pdf` CR002, azienda esercente CTT/TT stampata,
  validi fino al 30 giugno.
- `E26_E.pdf` 472 Pietrasanta-Viareggio-Massarosa.
- `E27...pdf` CP535 Camaiore-Viareggio, validi fino al 30 giugno.
- `E28.pdf` CK545 Viareggio-La Culla, azienda esercente CLUB stampata.
- `Linea Extr...pdf` Firenze-Lucca-Viareggio-Forte dei Marmi-Carrara.

Le date nei metadati PDF sono un indizio, non una prova: restano
gialli finché un periodo stampato non prova l'anno.

## Generazione

Città+anno verde: "Crea mappa anno YYYY" genera con aziende d'epoca e
percorsi provati nel sidecar `feditor_historical_YYYY.json` + CSV in
cartella mappa/TTData, linee/orari moderni spenti, geometria OSM di
oggi etichettata oggi, anti-crash 1600 tile/fasi 100 invariato.
