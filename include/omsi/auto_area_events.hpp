#pragma once
// R3/R4 clean rewrite: automatic-area plan + city events, Renew rules.
// The R8 kit allowed 1800 tiles; Renew keeps Ovi's anti-crash cap:
// block above 1600 tiles, phases of 100. Events never invent a
// diversion: only an unambiguous official alert may exclude segments.
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace omsi::autoarea {

inline constexpr int kMaxTiles = 1600;      // anti-crash, unchanged
inline constexpr int kPhaseTiles = 100;
inline constexpr double kCorridorMinM = 300.0;
inline constexpr double kCorridorMaxM = 1000.0;
inline constexpr double kDepotSearchMinM = 500.0;
inline constexpr double kDepotSearchMaxM = 6000.0;

struct AreaPlan {
    int tiles = 0;
    int phases = 0;
    bool allowed = false;
    std::string reason_it;
};

// Tiles from corridor length/width on the 300 m OMSI grid.
inline AreaPlan plan(double route_km, double corridor_m) {
    AreaPlan p;
    if (!std::isfinite(route_km) || !std::isfinite(corridor_m) ||
        route_km <= 0 || corridor_m < kCorridorMinM || corridor_m > kCorridorMaxM) {
        p.reason_it = "Corridoio fuori intervallo 300-1000 m o linea vuota.";
        return p;
    }
    double along = std::ceil(route_km * 1000.0 / 300.0);
    double across = std::ceil((2.0 * corridor_m) / 300.0) + 1.0;
    double t = along * across;
    p.tiles = t > 1e9 ? 1000000000 : (int)t;
    p.phases = (p.tiles + kPhaseTiles - 1) / kPhaseTiles;
    p.allowed = p.tiles <= kMaxTiles;
    p.reason_it = p.allowed
        ? "Area automatica permessa, fasi da 100 tile con checkpoint."
        : "Bloccato anti-crash: oltre 1600 tile. Riduci corridoio o "
          "dividi la linea; le fasi registrano il progresso, non sbloccano.";
    return p;
}

// Depot candidate: only explicitly tagged OSM sites count.
struct DepotCandidate {
    std::string name;
    double distance_m = 0;
    bool explicit_bus_depot_tag = false; // amenity=bus_station/depot etc.
    bool reachable_from_all_termini = false;
};
inline bool usable_primary_depot(const DepotCandidate& d) {
    return d.explicit_bus_depot_tag && d.reachable_from_all_termini &&
           d.distance_m >= 0 && d.distance_m <= kDepotSearchMaxM;
}
// No explicit reachable depot -> warning, never a fake depot.

// City events: calendar entry alone never closes a road.
struct EventAlert {
    bool official_feed = false;       // e.g. AT GTFS-RT alerts
    bool line_attribution_certain = false;
    bool period_active = false;
    bool closure_unambiguous = false;
};
enum class EventAction { ReportOnly, SimulateDiversion };
inline EventAction event_action(const EventAlert& a) {
    return (a.official_feed && a.line_attribution_certain &&
            a.period_active && a.closure_unambiguous)
               ? EventAction::SimulateDiversion
               : EventAction::ReportOnly;
}

} // namespace omsi::autoarea
