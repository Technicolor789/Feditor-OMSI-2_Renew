# Import GTFS da URL o portale orari

Riquadro in ricerca linee → Más opciones, testo esatto:
**Inserire URL dello .zip GTFS oppure portale orari dei PDF completi**

- Link diretto `.zip` GTFS: scaricato dentro Feditor in cache `.feditor/gtfs`, validato (`routes.txt`, `stops.txt`, `trips.txt`), poi indicizzato dal finder linee esistente (`source=1`, come file GTFS proprio). Nessun browser.
- Link portale orari: Feditor legge la pagina e cerca link `.zip` GTFS; se trova solo PDF orari completi li segnala in italiano (i PDF non sono linee importabili).
- Sicurezza: solo `https://` pubblico, niente credenziali nel link, niente localhost/rete privata, limite 400 MB, download `.part` + rename atomico, errori italiani.


## CCISS NAP nazionale — Dataset 5486 Lombardia (29 dicembre 2026)

Fonte segnalata da Ovi: https://www.cciss.it/nap/mmtis/public/catalog/Dataset/5486

Verifica: **non è GTFS**. È il dataset TPL Regione Lombardia del National Access Point italiano (CCISS, Regolamento UE 1926/2017) in **NeTEx profilo italiano livello 1**, distribuzione `gz:xml`, **50 elementi/operatori**: tra gli altri STAR Mobility, Autoguidovie, Arriva Italia, APAM, NET, Movibus, STIE, Autoservizi Forti, ATM, Trenord, Trenitalia, Brescia Trasporti, ATB, Lecco Trasporti. Contiene calendario, topologia/linee, orari e fermate.

Scheda catalogo pubblica senza login; licenza CC non dichiarata nella scheda (termini per dataset sul portale). Nessun endpoint download/API interno usato o inventato. In Feditor è registrata come fonte catalogo (`cciss-nap-lombardia-netex` in `tools/gtfs_sources.py`) e pulsante nel pannello Lombardia e nelle zone operatore: **il pulsante legge la scheda dentro Feditor** (scan della pagina catalogo, elenco risorse NeTEx dei 50 operatori, download/conversione e anteprima in app, import solo col pulsante «Importa queste linee in Feditor (OK mio)»); non apre il browser. I link di download presenti nella scheda (`.../download/blob/Asset/<id>/checkedResource` o `/resource`, gz:xml senza estensione) sono classificati `[NeTEx]` dallo scanner. Il NAP raccoglie dataset anche di altre regioni/operatori.

## Lettore NeTEx (29 dicembre 2026)

Il riquadro ora accetta anche **NeTEx (.xml/.xml.gz)**, profilo italiano
livello 1, da URL, da portale che lo serve, da crawl del sito operatore
(link `.xml`/`.xml.gz` classificati `[NeTEx]`) o da file locale.

- Parser streaming senza DOM (`src/routegen/netex_import.cpp`): gzip via
  miniz, limite 400 MB scaricati / 2 GB XML decompresso, tetti di sicurezza
  su corse e orari di passaggio.
- Legge operatori, linee, fermate (ScheduledStopPoint + assegnazioni a
  Quay/StopPlace con coordinate), journey pattern, corse con
  TimetabledPassingTime, DayType/giorni settimana, periodi operativi e
  assegnazioni data.
- Converte in **GTFS interno** in cache e mostra anteprima dentro Feditor
  (operatori, linee, fermate, corse, periodo, prime linee); import nel
  finder solo col pulsante «Importa queste linee in Feditor (OK mio)».
- Limiti onesti: niente shapes/tracciati (percorso fermata-fermata),
  frequenze/headway e profili NeTEx diversi dal livello 1 italiano possono
  dare corse saltate (conteggiate nelle note), calendario incompleto =
  periodo predefinito segnalato, coordinate mancanti restano mancanti.

## Fonti Lombardia dirette + usbshare KO (29 dicembre 2026)

Segnalate da Ovi e verificate lo stesso giorno:

- **STAR Mobility CCISS Asset 132349**, **Autoguidovie CCISS Asset 686247**,
  **ATM CCISS Asset 191301**: schede NeTEx profilo italiano livello 1,
  distribuzione `gz:xml`. Bottoni «leggi dentro Feditor» nel pannello
  Lombardia e nelle zone STAR/AGI/ATM: scan della scheda asset dentro
  l'app, risorsa NeTEx, conversione GTFS interno, anteprima, import solo
  col pulsante OK. Niente browser.
- **ATM Milano GTFS**: dataset Comune di Milano **ds929** e pagina AMAT
  danno lo stesso download diretto `https://dati.comune.milano.it/gtfs.zip`
  (GTFS generato da AMAT dai dati ATM, aggiornato circa ogni 2 settimane).
  Bottoni leggi-dentro per zip diretto, scheda ds929 e pagina AMAT.
- **Agenzia TPL GTFS** (`agenziatpl.it/open-data/gtfs`, CC BY 4.0): il
  catalogo si legge dentro Feditor, ma i file stanno su
  `usbshare.agenziatpl.it`, **KO/non disponibile** il 29/12/2026. I link
  usbshare sono classificati `[usbshare KO]`, in fondo alla lista, e
  cliccarli spiega il fallback senza scaricare niente né aprire il
  browser: CCISS NeTEx STAR/Autoguidovie/ATM o GTFS ATM Comune/AMAT.

## PDF orari importati dentro Feditor (29/12/2026, Ovi)
Tutti i bottoni PDF orari completi / singola fermata (pannello Lombardia, zone operatore, finestra storica operatori e palina Autoguidovie) leggono dentro Feditor: niente browser. Link PDF diretto o pagina operatore: scan, download in cache (max 50 MB), estrazione testo dai content stream FlateDecode, anteprima con codici linea e orari HH:MM trovati, import come sidecar `.txt`/`.json` accanto al PDF in cache col pulsante OK. Limite onesto: un PDF non diventa GTFS da solo, nessuna linea inventata; PDF scansionati senza testo danno sidecar vuoto dichiarato.


## Rettangolo PDF separato (29/12/2026, richiesta Ovi)

Subito sotto la barra di ricerca linee (Numero o nome), sempre visibile e non nascosto in Mas opciones, i PDF orari hanno un rettangolo separato con bordo: **Inserire link PDF orari completi oppure singola fermata**, campo URL suo, pulsante Leggi PDF / Anteprima e Scegli PDF dal computer (solo .pdf). Anteprima codici linea/orari e import sidecar avvengono solo dentro il rettangolo. Il riquadro GTFS/NeTEx non mescola piu i PDF; i bottoni PDF del pannello Lombardia puntano al rettangolo (link nel suo campo), i bottoni PDF duplicati nelle zone operatore sono stati rimossi.

## Risorse duplicate deduplicate (29/12/2026, screenshot Ovi)
Lo stesso Asset CCISS NeTEx compariva due volte (link `checkedResource` e `resource`, ritrovati su più pagine del catalogo). Ora lo scan deduplica per identità: id Asset CCISS quando presente, altrimenti URL normalizzato (maiuscole/frammento/slash finale/parametri tracking-sessione rimossi, parametri veri come palina `?p=` conservati). Una riga per Asset, con etichetta operatore per gli Asset verificati (STAR 132349, Autoguidovie 686247, ATM 191301, AddaBus 2000147, NET 131272) e guardia anti-duplicato anche nella lista UI.

## Audit operatori Lombardia (Ovi 2026-12-29 sera: manca ATB Bergamo e non solo)

Dropdown zone fonti: da 9 a 15 voci Lombardia. Aggiunte **ATB Bergamo,
Brescia Trasporti, TEB Tram Bergamo, STIE, FORTI, SAL** (registro operatori
ora 22 con TEB, prima assente del tutto). Pannello Lombardia e pannelli zona
con bottoni leggi-dentro: Brescia Trasporti NeTEx CCISS **Asset 132312**
verificato; ATB/TEB/STIE/FORTI dentro **Dataset 5486** (50 operatori, senza
Asset diretto verificato: si sceglie la risorsa operatore nell'elenco);
PDF orari ufficiali ATB linee / Brescia Mobilità / TEB fermate-e-orari /
STIE / FORTI orari / SAL nel rettangolo PDF. Air Pullman/Movibus/STAV/ATM
restano zone GTFS Agenzia TPL già indicizzate. Nessun GTFS inventato.

## Fix epico matching NeTEx (29/12/2026 sera)
Linee C/B/A/9001/179 presenti nel NeTEx ma segnalate assenti: l'indice deduplica per numero+nome+operatore e può tenere un route_id gemello senza corse. Ora ways_of prova route_id esatto, poi dimentica id/nome/operatore in scala e infine numero esatto filtrato per operatore/nome: un id vecchio non blocca più la linea. Errore in italiano con consiglio reimporta e log con route_id/agency_id. NeTEx: RouteRef e DirectionRef delle corse letti, direzione ritorno inferita dai capolinea inversi, ordinamenti stabili.

## Fix completo Pavia (29/12/2026, regressione 1.43)

Causa precisa: merge 1.44 e audit non hanno stretto il matching linee (i fix
175/epic lo hanno solo allargato). Il guasto era a monte: riferimenti NeTEx
che differiscono per versione/prefisso perdevano corse in conversione,
routes.txt teneva linee fantasma senza corse e l'indice le elencava o le
faceva ombra alla gemella con corse: anteprima diceva che la linea non era
più nel file della sua azienda (tutta Pavia: 175, 179, A, B, C, 9001...).

Fix: risoluzione riferimenti NeTEx per coda id (linea/pattern/route/punto/
operatore/daytype), direzioni opache DirectionRef mappate in modo coerente,
DayOffset mai perso, nomi DayType italiani (feriale/scolastico/sabato/festivo)
e periodi OperatingPeriod nel calendario, niente routes senza corse nel GTFS
convertito, indice consapevole delle corse (niente fantasma, dedupe preferisce
la route con corse), cache indice invalidata (feditor-lineas 4), ref con
prefisso azienda accettato in anteprima.

## Fix problemi audit (29/12/2026 sera, Ovi: trova problemi e fixa)

- **NeTEx Pavia, causa residua**: la risoluzione per coda id confrontava la
  versione (`IT:AGI:Line:175:1` -> coda `1`) con l'id locale dei ref senza
  versione: gli id versionati potevano ancora sparire. Ora canon per segmenti
  (via la versione numerica finale, chiavi id completo / Tipo:IdLocale /
  IdLocale, ambiguità mai indovinata), indicizzato una volta invece di
  scansione quadratica per corsa. Applicato anche a fermate/assegnazioni
  Quay-StopPlace, pattern, punti, periodi.
- Parser NeTEx: Quay annidato in StopPlace (e oggetti annidati in genere)
  non dimentica più il genitore; commenti/CDATA e `>` in attributi quotati
  non rompono i tag; entità numeriche (`&#232;`) decodificate; attributi
  parsati davvero (niente match dentro valori altrui).
- Gzip NeTEx: membro troncato = errore italiano, mai lettura a metà;
  membri concatenati letti tutti. Orari/coordinate/DayOffset validati
  (99:99, NaN e offset enormi non entrano nel GTFS convertito); fermate
  usate senza coordinate conteggiate nelle note; solo fermate usate dalle
  corse convertite in stops.txt (niente inutilizzate a 0,0 in anteprima).
- Anteprima: cache download aggiornata dopo 24 ore con fallback alla copia
  vecchia se il refresh fallisce (prima: mai aggiornata); scritture cache
  atomiche e controllate; URL privati/riservati bloccati con range corretti
  (172.16/12 ecc.); zip-bomb guard su whole().
- PDF: sidecar scritto **solo** col pulsante Importa (OK mio), non in
  anteprima; JSON con escape vero; orari validati (99:99 escluso); errore
  italiano se il salvataggio fallisce, pulsante disabilitato dopo import.
- UX: anteprima non più duplicata sotto il pannello zona; campi URL 4096
  con errore chiaro invece di troncamento silenzioso; risorse disabilitate
  durante la lettura.
- Indice: trips.txt fino a 64 MB packed (linee fantasma non tornano su
  file regionali grandi); cache indice con tutti i campi appiattiti
  (tab/newline nei nomi non la corrompono); directory zip remoto con
  controlli di bounds.
