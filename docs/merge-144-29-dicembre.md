# Merge Feditor 1.44 in Renew — 29 dicembre 2026

Upstream v1.44 (b2d10d5) + minor AGENTS.md (32a537f), base 1.43 (d9f002c).
Fix: unione mappe (riepilogo in inglese, mappe omonime), strade nuove N
seguono terreno, vista rilievo reale, ricerca texture ordinata, bottoni
finestre proprieta visibili, traduzioni EN, guida camera corretta,
highlight conflitti ID ImGui solo nei test scriptati, coop test locale
FEDITOR_COOP_DIR senza router/tunnel.

Renew preservato: updater/contatore spenti di default
(FEDITOR_RENEW_UPDATE_CHECK=1 / FEDITOR_RENEW_COUNT=1 per riaccendere),
safe_crt su getenv nuovi, finestra anno+citta, operatori Lombardia,
GTFS/NeTEx/PDF leggi-dentro, piazzole bus, guardia tile, Overpass gentile.
Limite: assets/ui/news/merge.jpg binario non caricabile via snapshot testuale.
