# R1–R8 restanti integrati puliti in Renew (30/12/2026)

Patch/script/binari dei kit R1–R8 mai applicati o eseguiti: pezzi
riscritti puliti, uno alla volta. Anti-crash invariato: blocco sopra
1600 tile (il kit R8 usava 1800, in Renew non passa), fasi da 100.

## Ere Versilia/Lucca documentate (`versilia_eras.hpp`)
- 1969–2004 CLAP (Consorzio Lucchese Autotrasporti Pubblici, nato
  1969) + F.lli Lazzi (1919). CLAP è il predecessore Versilia/Lucca.
- 2005–2011 VaiBus: CLAP + Lazzi + C.LU.B. nel consorzio dei lotti.
- 2012–2021 CTT Nord / VaiBus (aggregazione settembre/ottobre 2012).
- 2021 transizione, dal 1/11/2021 Autolinee Toscane gestore unico.
- Prima del 1969 e SITA in Versilia: da documentare, anni non inventati.
Fonti: it.wikipedia.org/wiki/CLAP, /wiki/Lazzi, en.wikipedia.org/wiki/
Compagnia_Toscana_Trasporti_Nord, cttnord.it/la-cooperativa/P/179,
trasparenza.comune.livorno.it (CTT Nord, subentro AT 1/11/2021).

## Area automatica ed eventi R3/R4 (`auto_area_events.hpp`)
Corridoio 300–1000 m, depositi solo con tag OSM esplicito entro
6000 m, primario solo se raggiungibile da tutti i capolinea, mai
deposito fittizio. Eventi: deviazione simulata solo con avviso
ufficiale, attribuzione linea certa, periodo attivo e chiusura
univoca; altrimenti solo report. Calendario da solo non chiude strade.

## Servizi COU R6 (`cou_services.hpp`) — richiesti esplicitamente
Centrale operativa simulata deterministica da variante: ospedali,
distributori, supermercati, scuole, mercati da siti OSM reali, max 3
per categoria, scene statiche solo con spazio e senza interferire
strada; senza spazio solo messaggio. Manutenzione, spazzamento,
assistenza, bus sostitutivo, cambio turno deposito. Tutto etichettato
simulato, nessuna corsa reale modificata, traffico estivo +12%.

## Turni R7 (`duty_plan.hpp`)
Turni macchina da corse generate, autisti virtuali separati solo
stesso punto fermata, pausa ≥5 min, dopo 240 min guida o 360 min
presenza (obiettivo di gioco, non regole lavoro reali). Catalogo
annunci testo ESTERNO/INTERNO, DEVIATA solo corsa davvero modificata.
Niente WAV SAPI eseguiti qui.

## HOF/IBIS R8 (`hof_ibis_pack.hpp`, `ibis_announce.hpp`)
Codici linea 3 cifre/percorso 2 cifre sintetici unici, esauriti =
stop senza duplicati, mai codici ufficiali AT. Nomi WAV sicuri
Windows o resta numerato con avviso. Adapter gameplay IBIS: tick con
telemetria bus (distanza lungo percorso, velocità, porte) restituisce
testo annuncio; senza telemetria OMSI resta muto, onesto.

## Cantieri placement (`versilia_placement.hpp`)
Piano placement agganciabile al generatore: solo tag OSM shipyard/
greenhouse/nursery, tetto 64, nocollision, trasporto notturno
7/14/21/28 23:00–23:20. O3D binari pack utente, licenza non scritta,
non ridistribuiti.

## Limiti onesti
Header/contratti puliti con test; aggancio UI/generatore e verifica
sul PC di Ovi restano il passo successivo, uno alla volta. Nessuna
compilazione MSVC in questo ambiente.
