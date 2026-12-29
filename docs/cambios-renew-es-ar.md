# Cambios de Feditor OMSI 2 Renew

Che, acá tenés el resumen de lo que suma este fork **Renew**, actualizado al 29/12/2026: armar líneas y mapas reales sin pelearte con mil pestañas, sin inventar datos y sin que el programa se te cuelgue.

[Español argentino](cambios-renew-es-ar.md) · [English](renew-changes-en.md) · [Italiano](cambiamenti-renew-it.md)

## Año + ciudad: líneas históricas sin verso

Escribís un año y una ciudad —2005 + Viareggio— y tocás Crear. Semáforo honesto: verde si el período impreso en la fuente incluye el año, amarillo si solo hay una pista (Wayback), rojo si la fuente es de otro año. Un GTFS actual no se convierte en 2005 por escribir 2005. Para Viareggio 2005 están probadas dos líneas Lazzi. Las calles salen de OpenStreetMap de hoy: el año histórico vale para líneas y horarios probados.

## Caja de enlace: GTFS, PDF y NeTEx dentro la app

En buscar líneas → Más opciones tenés la caja «Link al gtfs.zip oppure link al .PDF degli orari completi oppure orari singola fermata oppure NeTEx (.xml/.xml.gz)». Pegás un gtfs.zip directo, un PDF de horarios completos, un PDF de una sola parada, un NeTEx o el sitio de un operador sin PDF directo: Feditor recorre sus páginas de horarios/líneas/paradas, encuentra los recursos, los descarga en caché, te muestra empresa, líneas, paradas, servicios y período, y solo importa si tocás «Importa queste linee in Feditor (OK mio)». Nada de botones que solo abren el navegador como resultado. Solo https públicos, con límites de tamaño y errores en italiano simple.

## NeTEx italiano y CCISS NAP Lombardía

Feditor lee NeTEx perfil italiano nivel 1 (.xml/.xml.gz): operadores, líneas, paradas, patrones, servicios, horarios de paso y calendario, y lo convierte adentro a GTFS interno para buscar e importar. Del National Access Point CCISS están cargados el Dataset 5486 de Lombardía (50 operadores) y los Asset directos de STAR Mobility 132349, Autoguidovie 686247, ATM 191301, AddaBus 2000147 y NET Trasporti 131272, todos «leggi dentro Feditor». Límite honesto: sin shapes, el recorrido va de parada en parada.

## GTFS por internet y fuentes Lombardía

GTFS oficiales con caché, ETag/Last-Modified, hash SHA-256, tope de tamaño y validación de período: Toscana, Trenord, ATAC Roma, catálogo Mobility Database, datos.gov.it y más. Para Milán, el GTFS ATM directo del Comune (ds929) y de AMAT. El catálogo Agenzia TPL está marcado honesto: sus archivos viven en usbshare, hoy KO, con fallback a CCISS NeTEx y GTFS ATM. Si un feed no cubre el año pedido, no se maquilla.

## Operadores por región y z509

Elegís región y se cargan los operadores: Lombardía con 21 (STAR Mobility, Autoguidovie, AddaBus, ATM, Trenord, NET, Arriva, ASF, APAM, Linee Lecco y más, también en el desplegable de zonas), Toscana y Véneto con Dolomiti Bus. Solo enlaces verificados. La z509 se reconoce como STAR Mobility Motta Visconti–Milano Famagosta M2, desde el 14/09/2026, 38 servicios de ida y 36 de vuelta.

## Instant System, Trenord MIA y palinas Autoguidovie

Instant System 97 es Autolinee Toscane y 110 es Autoguidovie Pavia; sin número verificado no se inventa ninguno. Trenord usa Mia-Platform (MIA), no Instant System: sitio oficial y GTFS abierto, sin endpoints internos. Palina Autoguidovie con código de 3 letras + 3 números para el PDF de la parada, y selector de lote Real Time SE/MB/PD/CR/PV sin sesiones privadas guardadas.

## Playones, guardia de tiles y Overpass tranqui

Mejor reconocimiento de playones, dársenas y terminales de colectivos, con reintento de enganche más lejos sin inventar recorridos. Guardia de tiles de 300 m: verde hasta 400, amarillo hasta 900 por etapas, bloqueo sobre 1600, más control de calles/cruces/km. Overpass amable: máximo 2 pedidos a la vez, esperas reales ante 429/502/503/504 y caché atómica.

## Merge 1.40, 1.41, 1.42 y 1.43 — updater apagado

Renew trae Feditor 1.40 y 1.41 (paradas italianas BUS, lomos, campings; ideas de Luciano), 1.42 (actualizar mapa en el lugar, coordenadas ATM Milano corregidas, backup Geofabrik, depósitos y ciclovías de Luciano) y 1.43 (puentes, trenes y tranvías circulantes, fachadas inglesas). En Renew el actualizador obligatorio y el contador de usuarios vienen apagados por defecto, para que una release upstream no sobrescriba el fork: se prenden solo con FEDITOR_RENEW_UPDATE_CHECK=1 / FEDITOR_RENEW_COUNT=1.

## Warnings y estabilidad

Limpieza grande de warnings C++/Rust sin supresiones: shadowing, CRT inseguro, conversiones, nodiscard. Cuando un renombre apurado rompió la compilación, se reconoció, se corrigió y se agregaron pruebas. Meta: potente, liviano y lindo, pero primero que compile y no se caiga. La prueba verdadera de cada cambio es la build Windows en la PC de Ovi.

## Lo que todavía no hace

Límites honestos: NeTEx sin shapes (parada a parada); sitios que cargan enlaces solo con JavaScript pueden esconder recursos, ahí va el enlace directo; los horarios históricos probados se exportan como acompañantes y todavía no se escriben solos en todos los archivos OMSI 2; regiones nuevas se cargan de a poco, solo con fuentes verificadas y documentadas, sin endpoints internos.
