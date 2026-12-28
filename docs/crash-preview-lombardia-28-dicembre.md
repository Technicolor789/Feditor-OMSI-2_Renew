# Crash anteprima Lombardia 28 dicembre 2026

Dati Ovi: 6051 strade, 4135 archi, 1281 incroci, 334 km, 259 tile;
FATAL SEH 0xC0000005 READ 0xFFFFFFFFFFFFFFFF, thread principale;
stack draw_canvas route_preview_window.cpp:908, draw_route_preview, map_hub.

Causa: il job anteprima sostituisce la preview in modo asincrono.
refresh() a metà draw_canvas ridimensionava s.eff per la preview nuova,
mentre il disegno usava ancora il riferimento alla preview vecchia:
strade vecchie indicizzate con eff nuova (o preview liberata) = lettura
fuori limite, non memoria GPU RX 550 e non tile (259 erano pochi).

Fix: shared_ptr tenuto per tutto il frame, uscita per un frame se la
preview cambia a metà disegno con log "preview swapped mid-frame",
guardie indice su eff in draw/pick/hover/tool, classificazione strade
una volta sola invece di 3 passaggi, limiti workload strade/archi/
incroci/km oltre ai tile, checkpoint log leggibile con tutti i conteggi
a preview pronta e a generazione.

Prova Ovi: git pull, rebuild, stessa selezione Lombardia; nel log deve
comparire FEDITOR-RENEW checkpoint ... streets=6051 ... preview=ready.
Se crasha ancora: mandare ultime 50 righe log + breadcrumbs/minidump.
