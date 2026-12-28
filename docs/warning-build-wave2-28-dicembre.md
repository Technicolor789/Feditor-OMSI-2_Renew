# Warning build, seconda ondata (28 dicembre 2026)

Dal log di build `omsi_f4_viewer` (291 warning: 180 C4996, 78 C4456, 19 C4189,
11 C4834, 1 C4100, 1 C4127, 1 C4702). Alcuni C4996 in `perf_profile.hpp`,
`job_system.hpp` e `main_thread_watchdog.hpp` erano già corretti dal commit
precedente: quel log era partito prima del pull.

## Cosa è stato fatto

- **Sweep C4996 in tutto `src/` + `include/`** (codice proprio, `src/third_party`
  escluso): zero `getenv`/`fopen`/`sscanf`/`_wgetenv`/`u8path` fuori da
  `include/omsi/safe_crt.hpp`. Nuovi helper con lo stesso contratto delle
  chiamate sostituite, comportamento invariato:
  - `env_cached(name)`: come `getenv` (nullptr se assente, `""` se vuota,
    puntatore stabile), sotto `_dupenv_s` su Windows; valori in cache per il
    processo, perché sono interruttori di avvio/test.
  - `env_cached_wide(name)`: come `_wgetenv`, sotto `_wdupenv_s`.
  - `scan(...)`: come `sscanf` per formati numerici (niente buffer `%s`/`%c`),
    sotto `sscanf_s` su Windows.
  - `u8_path(utf8)`: `std::filesystem::path` da testo UTF-8, al posto di
    `u8path` deprecata in C++20.
  - Nessuna soppressione globale (`_CRT_SECURE_NO_WARNINGS`, `_SILENCE_*`,
    `#pragma warning` assenti).
- **C4456 (78)**: dichiarazioni che oscuravano rinominate nel loro scope
  (`fh`→`frame_h`, `st`→`st_in`, `w`→`w_in`, `now`→`now_in`, `u8`→`u8_str`,
  `file`→`tex_file`, `tile_key`→`make_tile_key`, `br/bg/bb`→`rail_r/g/b`, …),
  usi aggiornati, accessi a membri (`.st`, `->fh`) intatti.
- **C4189 (19)**: dichiarazioni morte rimosse (`z0`,
  `kk`, `bus_f*_was`, `surface_sig`, `ai_cache_*`, `sel_filter_anim`,
  `coop_asset_req_t`, `obj0`, `prr_budget`, `half`, `panel_rail`, `st` in coop).
  `kCullReassertFrames`, `kTol` e `kPeopleBeside` sono usate in lambda `[&]`:
  `constexpr`→`const`, così la cattura è un odr-use e MSVC non le segnala più.
- **C4834 (11)**: scarti `[[nodiscard]]` resi espliciti con `(void)`.
- **C4100**: parametro `origin` commentato in `rhi.hpp`.
- **C4127**: ramo `if (false && …)` disabilitato rimosso, resta il ramo vivo,
  con commento che spiega la prova disabilitata.

## Limiti onesti

- **C4702** in `mod_edit_test_mesh.inc.cpp` (riga 401 del log): non toccato.
  Il codice lì è raggiungibile (`emt_make_ui_acts` è chiamata), sembra un
  falso positivo dell'analisi MSVC sulle lambda annidate; se ricompare nel
  prossimo log si guarda con il contesto esatto.
- Verifica statica (`tests/test_no_build_warnings_wave2.py`, grep zero
  occorrenze pericolose); la build Windows vera resta la prova sul PC.
- File non ricompilati in quel log possono far emergere altri warning
  (shadowing/unused) al prossimo log: si correggono file per file. I C4996
  invece sono già azzerati in tutto il codice proprio.
