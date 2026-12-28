# Cambios de Feditor OMSI 2 Renew

Che, acá tenés el resumen de lo que suma este fork **Renew**. La idea es simple: que puedas armar líneas y mapas reales sin pelearte con mil pestañas, sin inventar datos y sin que el programa se te cuelgue a cada rato.

Si querés ir directo a lo importante, mirá primero la ventana **«Línea histórica: año + ciudad…»** en el menú **Mapas**.

## Año + ciudad: líneas históricas sin verso

- Escribís un **año** y una **ciudad** —por ejemplo, **2005 + Viareggio**— y tocás **Crear**.
- El programa te muestra qué fuentes hay, qué operadores trabajaban en la zona y qué se puede probar de verdad.
- Usamos un semáforo honesto:
  - **Verde:** el período impreso en la fuente incluye el año que pediste.
  - **Amarillo:** hay una pista, por ejemplo una captura de Wayback Machine, pero todavía no alcanza para afirmar el año.
  - **Rojo:** la fuente es de otro año. No la reetiquetamos como si fuera histórica.
- Un GTFS actual **no** se convierte en 2005 solo porque escribas 2005. Si no hay prueba, te lo decimos de frente.
- Para Viareggio 2005 ya están probadas dos líneas de Lazzi: **Casoli–Camaiore–Ospedale Versilia–Viareggio** y **Viareggio–Ospedale Versilia–Camaiore–Santa Lucia–La Culla**.
- También tenés botones para buscar en Wayback Machine y copiar consultas tipo `filetype:pdf` para encontrar horarios viejos en PDF.
- Ojo con esto: las calles y los edificios salen de OpenStreetMap de hoy. El año histórico vale para las líneas y los horarios que estén probados, no para fingir que toda la ciudad era igual en ese año.

## GTFS por internet

- Podés bajar GTFS oficiales y actualizados desde fuentes verificadas, con caché local para no descargar lo mismo veinte veces.
- Hay fuentes de Toscana, Lombardía, Trenord, ATAC Roma y el catálogo público de Mobility Database, entre otras.
- El descargador usa ETag y Last-Modified cuando el servidor los ofrece, guarda el hash SHA-256 y pone un tope de tamaño para cuidarte el disco.
- Antes de usar un feed, se revisa que el ZIP tenga los archivos necesarios y se lee el período real de vigencia.
- Si el feed no cubre el año que pedís, queda marcado como no válido para ese año. Nada de maquillarlo.

## Operadores por región

- Elegís la **región** y se te cargan los **operadores** de esa región.
- **Lombardía** ya viene cargada con 21 operadores: STAR Mobility, Autoguidovie, AddaBus, ATM, Trenord, NET, Air Pullman, Movibus, STAV, STIE, FORTI, ASF, Arriva, Bergamo Trasporti, Brescia Trasporti, APAM, Linee Lecco, SAL y más.
- **Toscana** también está cargada, con Autolinee Toscane y los operadores anteriores que sirven para buscar horarios históricos.
- Cada operador muestra solo enlaces verificados: sitio oficial, GTFS o catálogo. Si un dato no está confirmado, no te inventamos un enlace para rellenar.

## Línea z509 de STAR Mobility

- Si buscás **z509**, ahora te aparece como línea de **STAR Mobility**: **Motta Visconti–Milano Famagosta M2**.
- En la ventana ves las paradas principales, el período desde el **14/09/2026** y la cantidad de servicios: **38 de ida** y **36 de vuelta**.
- Los PDF originales no se republican en GitHub; quedan los datos extraídos y las fuentes oficiales citadas.

## Fuentes actuales: Instant System, STAR, AddaBus y Trenord

- **Instant System 97** es Autolinee Toscane.
- **Instant System 110** es Autoguidovie Pavia.
- Para **STAR Mobility** y **AddaBus** no hay un número de Instant System verificado, así que tenés el botón al sitio oficial. No inventamos números.
- **Trenord** usa **Mia-Platform (MIA)**, no Instant System. Por eso tenés sitio oficial y GTFS de datos abiertos de Lombardía, sin endpoints internos ni atajos raros.
- Todo esto es información actual: sirve para trabajar hoy, pero no prueba cómo era una línea en 2005.

## Paradas Autoguidovie por código de palina

- Podés escribir el **código de la palina** de Autoguidovie: **3 letras + 3 números**, por ejemplo `PLT081` o `PLT082`.
- Con ese código abrís el PDF oficial de horarios de esa parada.
- Si no sabés el código, tenés el botón de **Real Time Autoguidovie** para recuperarlo buscando la localidad, la parada o las paradas cercanas.
- No guardamos sesiones privadas en el código: el sitio crea la suya cuando entrás.

## Playones y terminales de colectivos

- Mejoramos la búsqueda de calles de servicio para que el programa reconozca mejor **playones, dársenas y terminales de colectivos**.
- Ahora se tienen en cuenta vías de servicio, plataformas de transporte público, estaciones de colectivos y áreas marcadas para bus.
- Si un punto de la línea no engancha en el primer intento, se reintenta un poco más lejos, con más costo, para no inventar un recorrido largo de la nada.
- Esto ayuda en casos como una terminal escolar donde el colectivo entra a una dársena y no pasa pegado a la calle principal.

## Guardia de tiles: que no se te muera el mapa

- Antes de generar, el programa cuenta los **tiles** de 300 metros y te avisa si el área es demasiado grande.
- Verde hasta 400 tiles, amarillo hasta 900 por etapas y rojo por encima de eso. Si pasás de 1600 tiles de una, la generación se bloquea para evitar cuelgues.
- También se controlan calles, arcos, cruces y kilómetros totales, porque un mapa puede ser chico en tiles pero pesadísimo en calles.
- La idea es que trabajes por corredores y por etapas, con registro de avance, en vez de pedir media provincia y mirar cómo se cierra todo.

## Overpass tranqui

- Las consultas a Overpass ahora son más amables: como máximo **2 pedidos a la vez** en todo el programa.
- Si el servidor responde 429, 502, 503 o 504, el programa espera de verdad, con pausas crecientes y mensajes claros.
- La caché se guarda de forma atómica, así un corte no te deja un archivo roto como si estuviera bien.
- Puede tardar un poco más cuando los servidores están cargados, pero no los martilla y la caché te salva la próxima vez.

## Warnings y estabilidad

- Hicimos una limpieza grande de **warnings** de compilación en C++ y Rust: shadowing, funciones CRT inseguras, variables muertas y conversiones peligrosas.
- En el camino rompimos la compilación dos veces con renombres apurados; lo reconocemos, lo corregimos y agregamos pruebas para que no vuelva a pasar igual.
- La meta sigue siendo la misma: **potente, liviano y lindo**, pero primero que compile y no se caiga.

## Merge con Feditor 1.40 y 1.41

- Renew ya trae los cambios de **Feditor 1.40**: calles angostas corregidas, edificios sobre la calzada descartados, rampas y baldosas táctiles, carteles y marcas, límites de velocidad de OpenStreetMap, lomos, cruces de vereda a vereda, estilo británico, tránsito de otro mapa, líneas completas y depósito a mano.
- También trae **Feditor 1.41**: paradas italianas con línea amarilla y «BUS» en los extremos, lomos y cruces elevados, campings con casitas, caravanas y carpas.
- **Gracias, Luciano**, amigo del corazón, por avisar de la 1.41 y por las tres ideas principales que el creador te reconoce en las notas oficiales.

## Lo que todavía no hace

Para que no te lleves una sorpresa, fijate en estos límites:

- La búsqueda histórica abre fuentes y te guía; todavía no lee sola todos los PDF dentro del ejecutable.
- Los horarios históricos probados se exportan como archivos acompañantes; todavía no se escriben solos en todos los archivos de horarios de OMSI 2.
- El generador interno todavía no está dividido en etapas reanudables completas dentro del ejecutable.
- Las regiones además de Lombardía y Toscana se van a ir cargando de a poco, solo con fuentes verificadas.

Si ves un dato raro, no lo fuerces: mirá la fuente, el período y el semáforo. Esa es la gracia de Renew: que puedas confiar en lo que estás armando.
