#pragma once
// R6 clean rewrite: simulated service scenarios + COU (centrale
// operativa simulata), explicitly requested. Deterministic synthetic
// calendar from a variant seed: same variant, same programme. Scenes
// are static/decorative, placed only where OSM sites really exist and
// space allows; messages never close roads or change real trips.
// Market dates are invented for the game and labelled simulated.
#include <cstdint>
#include <string>
#include <vector>

namespace omsi::cou {

inline constexpr int kMaxPerCategory = 3;

enum class SiteKind { Hospital, Fuel, Supermarket, School, Market,
                      Depot, Roadside };
enum class SceneKind { Ambulance, Tanker, Delivery, SchoolBus,
                       MarketStall, Maintenance, Sweeping, Assistance,
                       ReplacementBus, ShiftChange, MessageOnly };

struct Site {
    SiteKind kind = SiteKind::Roadside;
    std::string name;          // from OSM tags, never invented
    bool space_ok = false;     // clearance checked by caller
    bool interferes_road = false;
};

struct Scene {
    SceneKind kind = SceneKind::MessageOnly;
    std::string site_name;
    int day_of_month = 1;      // 1..28 simulated
    int minute = 0;            // simulated minute of day
    bool simulated = true;     // always: COU is a simulation
    std::string message_it;
};

inline std::uint32_t mix(std::uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16; return x;
}

inline SceneKind scene_for(SiteKind k) {
    switch (k) {
    case SiteKind::Hospital: return SceneKind::Ambulance;
    case SiteKind::Fuel: return SceneKind::Tanker;
    case SiteKind::Supermarket: return SceneKind::Delivery;
    case SiteKind::School: return SceneKind::SchoolBus;
    case SiteKind::Market: return SceneKind::MarketStall;
    case SiteKind::Depot: return SceneKind::ShiftChange;
    default: return SceneKind::MessageOnly;
    }
}

// Build the COU programme. At most 3 sites per category; a site with
// no space or road interference degrades to a message, never a block.
inline std::vector<Scene> programme(const std::vector<Site>& sites,
                                    std::uint32_t variant,
                                    const std::string& line) {
    std::vector<Scene> out;
    int per_kind[7] = {};
    for (const Site& s : sites) {
        int idx = (int)s.kind;
        if (idx < 0 || idx > 6 || per_kind[idx] >= kMaxPerCategory) continue;
        ++per_kind[idx];
        std::uint32_t h = mix(variant * 2654435761u + (std::uint32_t)idx * 97u +
                              (std::uint32_t)s.name.size());
        Scene sc;
        sc.site_name = s.name;
        sc.day_of_month = 1 + (int)(h % 28);
        sc.minute = (int)((h >> 8) % 1440);
        bool place = s.space_ok && !s.interferes_road && !s.name.empty();
        sc.kind = place ? scene_for(s.kind) : SceneKind::MessageOnly;
        sc.message_it = "COU simulata linea " + line + ": " +
            (place ? "scena di servizio presso " + s.name
                   : "nessuno spazio sicuro presso " + s.name +
                     ", solo messaggio simulato") +
            " (giorno " + std::to_string(sc.day_of_month) + ", simulato)";
        out.push_back(sc);
    }
    // Line services always present as messages at minimum.
    for (SceneKind k : {SceneKind::Maintenance, SceneKind::Sweeping,
                        SceneKind::Assistance, SceneKind::ReplacementBus}) {
        std::uint32_t h = mix(variant + (std::uint32_t)k * 131u);
        Scene sc; sc.kind = k;
        sc.day_of_month = 1 + (int)(h % 28);
        sc.minute = (int)((h >> 8) % 1440);
        sc.message_it = "COU simulata linea " + line +
                        ": servizio simulato, nessuna corsa reale modificata";
        out.push_back(sc);
    }
    return out;
}

// Summer daytime traffic weight from R6 (+12%, Jun-Aug generation).
inline double summer_traffic_factor(int generation_month) {
    return (generation_month >= 6 && generation_month <= 8) ? 1.12 : 1.0;
}

} // namespace omsi::cou
