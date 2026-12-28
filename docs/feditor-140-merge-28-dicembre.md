# Feditor 1.40 in Renew — 28 dicembre 2026

Versione modificata basata su Feditor di FelixAyram:
https://github.com/FelixAyram/Feditor-OMSI-2

Upstream verificato: release **v1.40**, pubblicata il 28 dicembre 2026,
commit `69a074c4ed8e205c7892aac8e6b0b72fbd50c311` su `main`.
La 1.40 comprende i commit `5c4cf34`, `cb142b0` e `69a074c` dopo la 1.39.

## Cosa cambia nella 1.40 (note ufficiali, in parole semplici)

- Strade a senso unico con una corsia in OpenStreetMap non escono più larghe
  solo 3 metri; bisogna rigenerare la mappa per vederlo.
- Un edificio il cui contorno attraversa la carreggiata viene lasciato fuori.
- Rampe ai marciapiedi con piastre, ali gialle e striscia tattile; cordoli
  abbassati e pavimentazione tattile ai nuovi incroci.
- Segni, cartelli, ringhiere e isolette: testo libero (per esempio SLOW o 20),
  frecce, triangoli, zone tratteggiate, cartelli di limite/direzione/destinazione.
- Limite di velocità reale da OpenStreetMap per ogni strada, con cartello dove
  cambia; il traffico lo rispetta e il minimapa lo mostra.
- Dossi e avvallamenti per l'acqua con lo strumento marciapiede-marcapiede.
- Attraversamento da marciapiede a marciapiede che si adatta a ciò che c'è sotto.
- Stile britannico: incroci, zebre e fermate come nel Regno Unito, anche scelto
  a mano; dettagli come ringhiere agli angoli e segnali SLOW dipinti.
- Traffico da un'altra mappa installata: auto e bus dei suoi depositi.
- Linee intere: una linea che gira in mezzo a una strada non viene più tagliata.
- Deposito a mano nell'anteprima: si marca la strada del deposito e il percorso
  fino all'inizio linea; il ritorno si calcola da solo.
- Linee senza ritorno numerato trovate (esempio ufficiale: A di La Spezia);
  le circolari mostrano dove vanno, non la terminale di partenza.
- Gente che sale e scende dalle auto parcheggiate e in doppia fila, vicino alla
  telecamera, con persone e traffico accesi. Le porte non si vedono aprire
  perché le auto OMSI sono un pezzo unico.
- Termini dell'autore in `NOTICE.md`/`AGENTS.md`: licenza AGPL-3.0, credito e
  nome/logo riservati, versione modificata da dichiarare come tale.

## Conflitto risolto

Un solo conflitto vero: `src/ui/route_preview_window.cpp`.
Upstream aggiunge lo strumento deposito a mano (tool 3); Renew aveva la guardia
anti-crash `eff_ok` sul clic destro. Risoluzione: entrambi, più controllo che
`seg + 1` stia dentro nodi e punti della strada prima di indicizzare.

## Renew preservato

- Finestra anno+città+Crea e fonti attuali Instant System 97/110, STAR Mobility
  e AddaBus siti ufficiali.
- Piazzole bus/capolinea scuole: service roads, platform/bus_station, snap
  90 m solo dove perso, fallback fermate entro 130 m.
- Guardia tile/workload anti-crash e Overpass gentile.
- Fix warning build e patch whitespace/CRLF.
- Test statici Renew: 34/34 prima del merge dei contenuti, più il test
  `tests/test_merge_140_preserves_renew.py`.

## Limiti onesti

- Build Windows vera da provare sul PC di Ovi: pull, build.bat, avvio,
  riprova 965 Via Milano scuole e Instant System 97/110.
- Il merge dei contenuti è stato applicato file per file perché la PR upstream
  aveva il conflitto sopra e il connettore GitHub non può creare un branch
  locale dal commit upstream per risolverlo nel ramo head; la PR #2 resta come
  riferimento e viene chiusa dopo l'applicazione dei contenuti.
