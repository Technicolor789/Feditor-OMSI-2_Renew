# Operatori per regione — 28 dicembre 2026

Idea di Ovi: «fai regione ed ogni regione carichi gli operatori».
Prima si sceglie la regione, poi il programma carica gli operatori
di quella regione. Caso che ha fatto nascere la cosa: linea **z509**,
che mancava: è **STAR Mobility** (Motta Visconti–Milano Famagosta M2,
PDF ufficiali starmobility.it dal 14/09/2026).

## Cosa c'è

- `tools/operator_registry.py`: registro operatori per regione.
  Lombardia completa (21 operatori: STAR Mobility, Autoguidovie AGI
  Milano/Pavia, AddaBus, ATM, Trenord, NET, Air Pullman, Movibus,
  STAV, STIE, FORTI, ASF, Arriva Bergamo/Brescia/Cremona, ATB
  Bergamo, Brescia Mobilità, APAM, Linee Lecco, SAL) e Toscana
  (Autolinee Toscane), Veneto (Dolomiti Bus). CLI: `list --region Lombardia`, `line z509`.
- Finestra «Linea storica: anno + città»: sezione «Operatori per
  regione» con selettore regione, ricerca linea (z509 → STAR
  Mobility), lista scorrevole operatori con pulsanti «Sito ufficiale»
  e «GTFS/Catalogo» solo dove la fonte è verificata.
- Catalogo GTFS ufficiale Agenzia TPL
  (https://agenziatpl.it/open-data/gtfs, CC BY 4.0): feed di Air
  Pullman, ATM (via Comune di Milano), Movibus, STAR Mobility, STAV,
  NET. Autoguidovie, STIE, FORTI e STAR Lodi risultano «dati non
  ancora disponibili» sulla pagina ufficiale: nessun link diretto
  inventato.
- Catalogo nazionale dati.gov.it GTFS
  (https://www.dati.gov.it/node/192?tags=gtfs): fonte di scoperta
  per dataset GTFS ufficiali di altre regioni. Controllo
  2026-12-29: la pagina tag GTFS elenca per esempio TPL Lecce
  (Regione Puglia), GTFS Milano AMAT (Comune di Milano) e tabelle
  Orario Ferroviario Regionale Lombardia/Trenord (Regione
  Lombardia). Nessun dataset Autoguidovie/AGI trovato su
  dati.gov.it (ricerca `site:dati.gov.it Autoguidovie GTFS` senza
  risultati): dati.gov.it NON è la fonte AGI e nessun endpoint AGI
  viene inventato da lì. Per AGI restano sito ufficiale Milano
  Sud-Est/Pavia 110, PDF palina/Real Time tools.autoguidovie.it e
  catalogo Agenzia TPL (feed AGI non ancora disponibile).
- Trenord: sito ufficiale trenord.it + GTFS diretto ufficiale
  dati.lombardia.it, CC-BY-4.0. Nessun numero Instant System
  Trenord verificato (controllo 2026-12-28): non inventarlo.
  Piattaforma app/dati Trenord: **Mia-Platform** (MIA), partner
  tecnologico ufficiale, non Instant System; fonte case history
  https://www.mia-platform.eu/it/case-history/trenord-la-piattaforma-digitale-della-mobilita-in-lombardia .
  Nessun endpoint MIA inventato: pulsante resta sito ufficiale/GTFS.
  Endpoint interno segnalato `/rest/render/station-details?mirCode=S01492`
  (Milano Forlanini): NON documentato ufficialmente, note legali
  Trenord vietano deep linking/riuso senza autorizzazione, quindi
  NON usato in Feditor; restano sito ufficiale e GTFS E015/dati.lombardia.

- Dolomiti Bus (Veneto, provincia di Belluno/Cortina/Feltre):
  pulsante orari ufficiali
  https://dolomitibus.it/it/l/orario-dolomiti/index , unico
  riferimento consigliato dall'azienda. Host segnalato da Ovi
  https://dolomitibus.origami.aesys.com/ : la pagina si presenta
  come microservizio API REST Origami/Aesys che rende disponibile
  GTFS da un feed pubblico ai dispositivi Dolomitibus. È
  integrazione dispositivi, NON un download GTFS pubblico
  documentato per terzi: non usato come GTFS in Feditor, nessun
  endpoint Origami inventato/chiamato. GTFS Dolomiti Bus su
  Mobility Database/BusOne = feed community, non ufficiale,
  escluso. GTFS diretto ufficiale non verificato (2026-12-29).

## Limiti onesti

- Solo siti ufficiali o cataloghi verificati: campo vuoto = fonte
  non ancora verificata, non si indovina (es. sito Air Pullman/STIE).
- Nessun numero Instant System inventato: verificati solo 97
  Autolinee Toscane e 110 Autoguidovie AGI Pavia; per Trenord,
  STAR Mobility, AddaBus e AGI Milano/Z nessun numero verificato.
- Orari attuali e GTFS di oggi NON sono una prova storica per un
  anno passato: per lo storico servono PDF datati/Wayback o feed
  archiviati con periodo provato.
- Altre regioni: registro da popolare con fonti verificate; per ora
  catalogo nazionale dati.gov.it GTFS + Mobility Database, nessun
  operatore inventato.
- La ricerca linee core dell'editor non è ancora collegata al
  registro: questa è la base registro + UI fonti, dichiarata così.

## z509 dataset dai PDF di Ovi

- `Linea_Z509.pdf`: orari validi dal **14 settembre 2026**, stampato
  28-12-2026; andata 38 corse, ritorno 36, Lun-Ven e Sab.
- Fermate principali: Trivolzio, Bereguardo, Motta Visconti,
  Casorate Primo, Vernate, Noviglio Santa Corinna, Binasco,
  Milano Famagosta M2.
- PDF ritorno feriale più vecchio: contenuto senza data validità,
  nota scolastici lunedì-venerdì; nome file non usato come prova.
- Estratto in `tools/z509_star_dataset.json`; PDF originali NON
  ripubblicati su GitHub.
- AllTransUA route 14450: pagina non leggibile in verifica testuale,
  registrata solo come candidata da verificare, non fonte dati.


- Arriva Italia Bergamo: Swagger Origami/Aesys segnalato da Ovi
  https://arriva.origami.aesys.com/swagger/index.html mostra
  `GET /api/Transits/getNextStopTransitsBERGAMO` con parametri
  `stopId`, `platform`, `from`, `to`, `maxTransits`. La pagina è
  raggiungibile, ma controllo 2026-12-29 non ha trovato
  documentazione/termini pubblici Arriva/Aesys che autorizzino uso
  da terzi; sembra integrazione dispositivi Origami come Dolomiti
  Bus. Quindi NON usato in Feditor: nessun pulsante API, nessuna
  chiamata automatica, nessuno scraping. Resta sito ufficiale
  Arriva; se Arriva/Aesys pubblicano termini chiari, si rivaluta.

## Arriva Italia: sito ufficiale + GTFS catalogo (2026-12-29)

- Siti orari ufficiali verificati: Bergamo/Lecco
  https://bergamo.arriva.it/orari-e-percorsi/ , Brescia
  https://brescia.arriva.it/orari-e-percorsi/ , Cremona
  https://cremona.arriva.it/orari-e-percorsi/ .
- GTFS ufficiale diretto Arriva/Agenzia TPL/dati.gov.it: non
  verificato. Agenzia TPL GTFS copre bacino Milano/Monza/Lodi/Pavia,
  non Bergamo/Brescia/Cremona.
- Catalogo Mobility Database https://mobilitydatabase.org/feeds/gtfs/mdb-3746
  elenca Arriva Italia come **BusOne Community Feed**, periodo
  2026-08-28/2027-06-08. È rielaborato: attribuzione BusOne e fonte
  originale, non presentarlo come GTFS ufficiale Arriva.
- Origami/Aesys Arriva: non usato, vedi nota sopra.

## PDF orari Lombardia: completi + palina (2026-12-29)

Idea di Ovi: per la Lombardia usare i PDF degli orari divisi per
palina e anche completi, così il lavoro viene meglio. Registro e UI
hanno ora due pulsanti separati dove la fonte è verificata:
«PDF orari completi» (pagina ufficiale orari/PDF per linea) e
«PDF palina/fermata» (singola fermata, dove esiste davvero).

- AGI Milano Sud-Est: completi sul sito ufficiale Milano Sud-Est;
  palina singola con codice 3 lettere + 3 numeri via Real Time
  tools.autoguidovie.it (lotto=SE) e sezione palina in finestra.
  AGI Pavia: rete Instant System 110, nessuna palina separata
  verificata.
- STAR Mobility: pagina ufficiale orari autobus con PDF per linea
  (es. z509). ATM: PDF fermata su orari.atm.it verificati (es.
  linea 925), nessuna pagina indice PDF verificata: pulsante vuoto,
  non inventato. Trenord: pagina ufficiale routes-and-timetables
  con ricerca linea/stazione; nessun PDF quadro completo separato
  verificato, endpoint interni non usati.
- Arriva Bergamo/Brescia/Cremona, ASF, APAM (orari completi linee),
  Linee Lecco, ATB Bergamo, Brescia Mobilità, NET, Movibus, STAV,
  AddaBus, SAL: pagina ufficiale orari/PDF completi verificata;
  palina singola non verificata, campo vuoto.
- PDF attuali NON sono una prova storica: per un anno passato
  servono PDF datati con periodo stampato che copre quell'anno.

## Lista GTFS core Lombardia: operatori mancanti (2026-12-29)

Ovi ha mostrato la lista zone GTFS core con solo Lombardia ATM,
AirPullman, Movibus, NET, STAV e Lombardy: «non hai messo niente».
Quella lista viene dal finder core (`country_files` in
`src/routegen/line_index.inc.cpp`: catalogo Mobility Database +
Transitous), non dalla finestra storica.

- **Trenord**: GTFS ufficiale dati.lombardia.it CC BY 4.0 aggiunto a
  `kOwn` in `src/routegen/osm_data.cpp`, cosi' il finder core lo
  indicizza; duplicato Transitous Lombardia-Trenord saltato.
- **STAR Mobility, AGI, AddaBus, APAM, Linee Lecco**: orari NeTEx via
  NAP nazionale/Regione Lombardia e/o PDF ufficiali; nessun GTFS
  ufficiale diretto verificato, quindi nessun feed inventato nel core.
- **Arriva, ASF**: solo GTFS BusOne Community nel catalogo Mobility
  Database (Arriva mdb-3746, ASF mdb-3749), rielaborato e non
  ufficiale operatore; nessuna API Origami/Aesys usata.
- Nella stessa UI core (ricerca linee, «More options», paese Italia)
  pannello «Lombardia: STAR, AGI, AddaBus, Trenord, Arriva, ASF, APAM,
  Linee Lecco» con pulsanti catalogo/sito ufficiale/PDF orari,
  aperti nel browser su click. Registro allineato in
  `tools/operator_registry.py`.


## CCISS NAP nazionale — Dataset 5486 Lombardia (29 dicembre 2026)

Fonte segnalata da Ovi: https://www.cciss.it/nap/mmtis/public/catalog/Dataset/5486

Verifica: **non è GTFS**. È il dataset TPL Regione Lombardia del National Access Point italiano (CCISS, Regolamento UE 1926/2017) in **NeTEx profilo italiano livello 1**, distribuzione `gz:xml`, **50 elementi/operatori**: tra gli altri STAR Mobility, Autoguidovie, Arriva Italia, APAM, NET, Movibus, STIE, Autoservizi Forti, ATM, Trenord, Trenitalia, Brescia Trasporti, ATB, Lecco Trasporti. Contiene calendario, topologia/linee, orari e fermate.

Scheda catalogo pubblica senza login; licenza CC non dichiarata nella scheda (termini per dataset sul portale). Nessun endpoint download/API interno usato o inventato. In Feditor è registrata come fonte catalogo (`cciss-nap-lombardia-netex` in `tools/gtfs_sources.py`) e pulsante nel pannello Lombardia: serve a scoprire/ricercare, **non importa linee finché la conversione NeTEx→GTFS non sarà implementata e verificata**. Il NAP raccoglie dataset anche di altre regioni/operatori.
