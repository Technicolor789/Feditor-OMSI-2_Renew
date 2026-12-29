# Import GTFS da URL o portale orari

Riquadro in ricerca linee → Más opciones, testo esatto:
**Inserire URL dello .zip GTFS oppure portale orari dei PDF completi**

- Link diretto `.zip` GTFS: scaricato dentro Feditor in cache `.feditor/gtfs`, validato (`routes.txt`, `stops.txt`, `trips.txt`), poi indicizzato dal finder linee esistente (`source=1`, come file GTFS proprio). Nessun browser.
- Link portale orari: Feditor legge la pagina e cerca link `.zip` GTFS; se trova solo PDF orari completi li segnala in italiano (i PDF non sono linee importabili).
- Sicurezza: solo `https://` pubblico, niente credenziali nel link, niente localhost/rete privata, limite 400 MB, download `.part` + rename atomico, errori italiani.


## CCISS NAP nazionale — Dataset 5486 Lombardia (29 dicembre 2026)

Fonte segnalata da Ovi: https://www.cciss.it/nap/mmtis/public/catalog/Dataset/5486

Verifica: **non è GTFS**. È il dataset TPL Regione Lombardia del National Access Point italiano (CCISS, Regolamento UE 1926/2017) in **NeTEx profilo italiano livello 1**, distribuzione `gz:xml`, **50 elementi/operatori**: tra gli altri STAR Mobility, Autoguidovie, Arriva Italia, APAM, NET, Movibus, STIE, Autoservizi Forti, ATM, Trenord, Trenitalia, Brescia Trasporti, ATB, Lecco Trasporti. Contiene calendario, topologia/linee, orari e fermate.

Scheda catalogo pubblica senza login; licenza CC non dichiarata nella scheda (termini per dataset sul portale). Nessun endpoint download/API interno usato o inventato. In Feditor è registrata come fonte catalogo (`cciss-nap-lombardia-netex` in `tools/gtfs_sources.py`) e pulsante nel pannello Lombardia: serve a scoprire/ricercare, **non importa linee finché la conversione NeTEx→GTFS non sarà implementata e verificata**. Il NAP raccoglie dataset anche di altre regioni/operatori.
