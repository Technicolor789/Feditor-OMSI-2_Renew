#pragma once
// Anti-crash tile guard (Renew): a route preview with 3595 tiles closed the
// exe while downloading streets. Generation is therefore phased and very
// large single-shot areas are refused before work starts, with a plain
// Italian explanation and a checkpoint log line the user can resume from.
#include <algorithm>
#include <cstddef>
#include <string>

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
        v.message_it = "Area grande: generazione a fasi sul corridoio linea, salvataggio a ogni fase.";
    } else if (tiles <= kBlockTiles) {
        // Warn with phases up to 1600; only above 1600 is blocked.
        v.level_it = "rosso";
        v.message_it = "Molti tile: generazione a fasi da 100 tile sul corridoio linea, salvataggio a ogni fase. Sopra 1600 tile viene bloccata.";
    } else {
        v.allowed_single_shot = false;
        v.level_it = "rosso-bloccato";
        v.message_it = "Bloccato anti-crash: migliaia di tile chiudono l'exe. Scegli una linea sola, buffer corridoio 600 m, fasi da 100 tile con log.";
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

} // namespace omsi::tile_guard
