# Feditor Renew fixpack (carta bianca Ovi, 28 dicembre 2026)

Base: Feditor 1.39 upstream merged. Renew adds what original does not have:

## Anti-crash tile guard in C++ preview
- `include/omsi/tile_guard.hpp`: verde ≤400, giallo ≤900, rosso a fasi ≤1600, **bloccato >1600 tile**.
- Route preview: Generate disabled above 1600 with Italian explanation/tooltip; `close(true)` re-checks (defense in depth); checkpoint log line `FEDITOR-RENEW checkpoint tiles=… phase_done=0/N … resume=last_saved_phase`.
- Honest limit: generator itself is not yet split into resumable phases; log/checkpoint + block prevent the 3595-tile crash path. Phased plan is in `tools/map_plan.py:phase_plan()`.

## Historical year + city
- Toscana predecessor operator register in the C++ window (Lazzi, CTT/Vaibus, ATAF, CAP, BluBus, Tiemme, PiùBus, SITA…).
- Wayback CDX buttons per domain (snapshot window year-1…year+2, PDF + city filter; printed period decides green/yellow/red).
- Copy `filetype:pdf` queries. No Google scraping.
- Viareggio 2005 Lazzi green: export JSON + stops CSV sidecar (32 stops, example times, source links). Original PDFs not republished.
- `tools/historical_schedule.py` does the same export from `docs/historical-lines-viareggio-2005.json`, with OSM stop-name match keys (candidate only).

## Real map / licences
- Geometry OSM today (© OpenStreetMap contributors, ODbL), timetable year proven separately; a 2005 line on today's streets is labelled exactly that.
- Corridor first (600 m buffer), phases of 100 tiles, one line at a time for large areas.

## Try it (Windows)
```powershell
cd D:\Feditor-OMSI-2_Renew
git pull
$env:VCPKG_ROOT="D:\vcpkg"; $env:PATH="D:\CMake\cmake-4.5.2-windows-x86_64\bin;$env:PATH"; .\build.bat
.\build\Release\omsi_f4_viewer.exe
```
Menu Mappe → Linea storica: 2005 + Viareggio + Crea → export sidecar / Wayback buttons.
Route preview with >1600 tiles: Generate stays disabled with anti-crash message.
