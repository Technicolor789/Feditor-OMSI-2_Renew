#pragma once
// Anti-crash tile guard (Renew): a route preview with 3595 tiles closed the
// exe while downloading streets. Generation is therefore phased and very
// large single-shot areas are refused before work starts, with a plain
// Italian explanation and a checkpoint log line the user can resume from.
#include <algorithm>
#include <cstddef>
#include <string>
#include <cmath>

namespace omsi::tile_guard {

inline constexpr std::size_t kSafeTiles = 400;
inline constexpr std::size_t kWarnTiles = 900;
inline constexpr std::size_t kBlockTiles = 1600;
inline constexpr std::size_t kPhaseTiles = 100;
inline constexpr int kCorridorBufferM = 600;

struct Verdict {
    std::size_t tiles = 0;
    std::size_t phases = 0;
    bool allowed_single_shot = true;
    const char* level_it = "verde";
    std::string message_it;
};

[[nodiscard]] inline Verdict evaluate(std::size_t tiles) {
    Verdict v;
    v.tiles = tiles;
    v.phases = tiles == 0 ? 0 : (tiles + kPhaseTiles - 1) / kPhaseTiles;
    if (tiles <= kSafeTiles) {
        v.level_it = "verde";
        v.message_it = "Area sicura: generazione in una fase.";
    } else if (tiles <= kWarnTiles) {
        v.level_it = "giallo";
        v.message_it = "Area grande: generazione con checkpoint ogni 100 tile sul corridoio linea.";
    } else if (tiles <= kBlockTiles) {
        // Warn with phases up to 1600; only above 1600 is blocked.
        v.level_it = "rosso";
        v.message_it = "Molti tile: generazione con checkpoint ogni 100 tile sul corridoio linea. Sopra 1600 tile viene bloccata: le fasi registrano il progresso, non sbloccano il blocco.";
    } else {
        v.allowed_single_shot = false;
        v.level_it = "rosso-bloccato";
        v.message_it = "Bloccato anti-crash: migliaia di tile chiudono l'exe. Le fasi da 100 tile sono checkpoint dentro una generazione permessa, non sbloccano questo blocco. Scegli una linea sola o riduci il raggio.";
    }
    return v;
}

[[nodiscard]] inline std::string checkpoint_line(std::size_t tiles, std::size_t phase_done) {
    const Verdict v = evaluate(tiles);
    return "FEDITOR-RENEW checkpoint tiles=" + std::to_string(tiles) +
           " level=" + v.level_it + " phase_done=" + std::to_string((std::min)(phase_done, v.phases)) +
           "/" + std::to_string(v.phases) + " phase_tiles=" + std::to_string(kPhaseTiles) +
           " corridor_buffer_m=" + std::to_string(kCorridorBufferM) +
           " resume=last_saved_phase";
}

// Workload beyond tiles (Renew, Lombardia crash 2026-12-28): 259 tiles were
// "few", yet the preview held 6051 streets / 4135 edges / 1281 crossings /
// 334 km. Tiles alone do not describe the load on a small GPU (RX 550) or
// the generator, so streets/edges/crossings/km get their own warn/block
// limits. The Lombardia numbers stay allowed (the crash was an index bug,
// fixed in route_preview_window.cpp); only far larger loads are refused.
inline constexpr std::size_t kWarnStreets = 8000, kBlockStreets = 20000;
inline constexpr std::size_t kWarnEdges = 6000, kBlockEdges = 15000;
inline constexpr std::size_t kWarnCrossings = 2000, kBlockCrossings = 5000;
inline constexpr double kWarnStreetKm = 500.0, kBlockStreetKm = 1000.0;

struct Workload {
    std::size_t tiles = 0, streets = 0, edges = 0, crossings = 0;
    double street_km = 0.0;
};

// True only when street i exists in BOTH the preview and the per-street
// state array. The preview job swaps previews asynchronously; indexing one
// with the other's size was the 0xC0000005 read at 0xFFFFFFFFFFFFFFFF.
[[nodiscard]] inline bool index_ok(std::size_t i, std::size_t streets, std::size_t eff) {
    return i < streets && i < eff;
}

[[nodiscard]] inline Verdict evaluate_workload(const Workload& w) {
    Verdict v = evaluate(w.tiles);
    // A non-finite street_km (bad coordinates upstream) must not slip past
    // every ">" comparison and defeat the guard: treat it as blocked.
    const bool block = w.streets > kBlockStreets || w.edges > kBlockEdges ||
                       w.crossings > kBlockCrossings || w.street_km > kBlockStreetKm ||
                       !std::isfinite(w.street_km);
    const bool warn = w.streets > kWarnStreets || w.edges > kWarnEdges ||
                      w.crossings > kWarnCrossings || w.street_km > kWarnStreetKm;
    if (block) {
        v.allowed_single_shot = false;
        v.level_it = "rosso-bloccato";
        v.message_it = "Bloccato anti-crash: troppe strade/incroci anche con pochi tile. Le fasi da 100 tile sono checkpoint, non sbloccano questo blocco. Scegli una linea sola o riduci il raggio.";
    } else if (warn && v.allowed_single_shot) {
        v.level_it = "giallo";
        v.message_it = "Molte strade/incroci: generazione con checkpoint ogni 100 tile sul corridoio linea.";
    }
    return v;
}

[[nodiscard]] inline std::string checkpoint_line(const Workload& w, std::size_t phase_done) {
    const Verdict v = evaluate_workload(w);
    return checkpoint_line(w.tiles, phase_done) +
           " streets=" + std::to_string(w.streets) + " edges=" + std::to_string(w.edges) +
           " crossings=" + std::to_string(w.crossings) +
           " street_km=" + std::to_string(std::isfinite(w.street_km) ? static_cast<long long>(std::llround(w.street_km)) : -1LL) +
           " level=" + v.level_it;
}

} // namespace omsi::tile_guard
