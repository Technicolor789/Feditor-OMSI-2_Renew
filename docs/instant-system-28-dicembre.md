# Instant System in Feditor Renew (28 dicembre 2026)

Nella finestra **Linea storica: anno + città**, sezione
**Instant System (orari attuali)**, due pulsanti aprono il browser:

- **97 Autolinee Toscane** — https://sim.97.prod.instant-system.com/it
  (verificato il 28/12/2026: le note legali Instant System
  `disclaimer_97.html` nominano l'app di Autolinee Toscane S.p.A.
  sviluppata da Instant System).
- **110 Autoguidovie AGI Pavia** — https://sim.110.prod.instant-system.com/it
  (rete AGI di Pavia, link fornito e verificato in chat).

## Limiti onesti

- Sono **orari attuali** della rete: utili per controllare linee e
  fermate di oggi.
- **Non** sono una prova storica per un anno passato: per il verde
  servono PDF datati/Wayback o feed archiviati con periodo provato.
- **Non** sono un GTFS scaricabile automaticamente: nessun endpoint
  pubblico documentato usato; Feditor apre solo il browser su click.
- Nessun numero AGI Milano/linee Z verificato: non inventarlo.

## STAR Mobility e AddaBus (aggiunti 28 dicembre 2026)

Richiesti da Ovi nella stessa sezione, ora chiamata
**Fonti attuali (Instant System e siti ufficiali)**.

- **STAR Mobility** (Lodi, Milano Sud-Ovest, Pioltello, Cremona,
  Cernusco, Vigevano, Casalpusterlengo): nessun numero Instant System
  verificabile (`site:prod.instant-system.com "Star Mobility"` senza
  risultati; app My STAR Mobility di Mercurio TPL, Bus Sapiens di TEQ).
  Pulsante al sito ufficiale orari:
  https://starmobility.it/orari-autobus/
- **AddaBus** (Vimercate, Bussero, Bergamo/Lecco): nessun numero
  Instant System verificabile (ricerche senza risultati pertinenti;
  gruppo Autoguidovie, app Autoguidovie). Pulsante al sito ufficiale:
  https://addabus.it/

Stessi limiti: orari attuali, non prova storica, nessun GTFS
scaricato automaticamente da questi pulsanti.

## Autoguidovie: PDF orari singola palina (aggiunto 28 dicembre 2026)

Nella stessa sezione **Fonti attuali** c'è il campo
**Codice palina Autoguidovie** (esempio `PLT082`) e il pulsante
**Apri PDF orari palina Autoguidovie**. Il codice è validato
alfanumerico (solo lettere e numeri, 3–12 caratteri, spazi rimossi,
maiuscole) prima di costruire l'URL ufficiale:

https://tools.autoguidovie.it/OrariPaline/infoOrari.aspx?p=PLT082

Si apre solo il browser sul PDF ufficiale: nessuno scraping.
Sono orari attuali della singola palina, non una prova storica
per un anno passato.

## Trenord (controllato 28 dicembre 2026)

Ovi ricordava Trenord su Instant System ma non il numero. Controllo
fatto senza inventare: ricerche `site:instant-system.com Trenord`,
`site:instant-system.com/disclaimers Trenord` e
`"Trenord" "Instant System" app` senza risultati pertinenti; l'app
ufficiale Trenord usa la piattaforma digitale **Mia-Platform**:
la case history ufficiale Mia-Platform dice che Trenord ha scelto
Mia-Platform per organizzare/centralizzare/esporre i dati verso
l'app ufficiale Trenord (partner tecnologico, piattaforma digitale
unica con dati programmati e in tempo reale). Fonte:
https://www.mia-platform.eu/it/case-history/trenord-la-piattaforma-digitale-della-mobilita-in-lombardia
Quindi Trenord = **MIA / Mia-Platform, non Instant System**.
Nessun endpoint MIA pubblico viene inventato o usato da Feditor. Quindi **nessun numero Instant System Trenord
verificato** e nessun pulsante `sim.<numero>` per Trenord.

In Feditor, Trenord resta in **Operatori per regione → Lombardia**
con sito ufficiale https://www.trenord.it/ e GTFS ufficiale
dati.lombardia.it (CC-BY-4.0, già in `tools/gtfs_sources.py`), più
pulsante **Trenord orari (sito ufficiale)** in Fonti attuali.
Orari attuali, non prova storica. Se Ovi ritrova il link Instant
System esatto con le linee Trenord, si verifica da quel link e solo
allora si aggiunge il numero.

## Endpoint Trenord station-details: NON usato (controllato 28 dicembre 2026)

Link segnalato da Ovi:
`https://www.trenord.it/rest/render/station-details?mirCode=S01492`
(`S01492` = Milano Forlanini).

Verifica prudente: nessuna documentazione pubblica ufficiale trovata
per questo percorso `/rest/render/station-details`; sembra un
endpoint interno del sito/app Trenord, non un'API pubblica
documentata per terzi. Le API Trenord documentate ufficialmente
sono quelle del catalogo E015 Regione Lombardia (Motore Orario,
Stato direttrici, GTFS Static e Real-time) e il GTFS ufficiale
dati.lombardia.it CC-BY-4.0 gia usato da Feditor.

Inoltre le note legali/copyright Trenord vietano riproduzione,
ritrasmissione e uso dei contenuti senza autorizzazione e vietano
il deep linking alle pagine interne senza passare dalla home page:
https://www.trenord.it/copyright/

Decisione: **endpoint NON aggiunto a Feditor**, nessun pulsante,
nessuna chiamata automatica, nessuno scraping. Restano sito
ufficiale Trenord e GTFS ufficiale dati.lombardia.it. Se Trenord
pubblica documentazione/licenza per questo endpoint, si rivaluta.
