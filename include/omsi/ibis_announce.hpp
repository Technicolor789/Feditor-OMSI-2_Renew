#pragma once
// Renew: IBIS announcement state machine, adapted cleanly from Ovi's
// Feditor 1.44 R8 kit (ibis_pack.hpp). Standalone on purpose: no file I/O,
// no SAPI/PowerShell, no invented official codes. It is an adapter contract
// for the bus telemetry hook (GameplayAdapter below); OMSI itself must
// supply distance/doors via bus script/telemetry, Feditor cannot read
// the running game. Nothing claims a real AT/operator IBIS code.
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace omsi::ibis {

// One telemetry sample. distance_m is measured along the actual path to
// the next stop (not straight-line GPS distance).
struct AnnounceInput {
    int trip = 0;
    int stop = 0;
    double distance_m = 1e9;
    double speed_kmh = 0;
    bool doors_open = false;
    bool terminal = false;
    bool departure_known = false;
    int departure_min = 0; // minutes after midnight, may exceed 1440
};

struct AnnounceState {
    int trip = -1;
    int stop = -1;
    bool approaching = false;
    bool arrived = false;
    bool departed = false;
};

struct AnnounceResult {
    bool next_stop = false;
    bool arrival = false;
    bool departure = false;
    int departure_min = 0;
};

// Each event fires once per trip/stop. No automatic skip: if the vehicle
// passes a stop without opening doors, the caller decides what to do.
inline AnnounceResult update(AnnounceState& state, const AnnounceInput& in) {
    if (state.trip != in.trip || state.stop != in.stop)
        state = AnnounceState{in.trip, in.stop, false, false, false};
    AnnounceResult r;
    if (!std::isfinite(in.distance_m) || !std::isfinite(in.speed_kmh) || in.distance_m < 0)
        return r;
    if (!state.approaching && !state.arrived && in.distance_m <= 150.0 &&
        in.distance_m > 15.0 && in.speed_kmh > 1.0) {
        r.next_stop = true;
        state.approaching = true;
    }
    if (!state.arrived && in.distance_m <= 15.0 && in.speed_kmh <= 2.0 && in.doors_open) {
        r.arrival = true;
        state.arrived = true;
        state.approaching = true;
    }
    if (state.arrived && !state.departed && in.doors_open && in.terminal &&
        in.departure_known && in.departure_min >= 0 && in.departure_min < 2880) {
        r.departure = true;
        r.departure_min = in.departure_min;
        state.departed = true;
    }
    return r;
}

inline std::string spoken_departure(int mins) {
    std::ostringstream o;
    o << "Prossima partenza alle ore " << ((mins / 60) % 24) << " e "
      << std::setfill('0') << std::setw(2) << (mins % 60) << ".";
    return o.str();
}

// Gameplay adapter: feed one telemetry sample per frame/tick from the
// bus script; returns the announcement text to play, empty = silence.
// This is the wiring point; without telemetry it stays silent.
struct GameplayAdapter {
    AnnounceState state;
    std::string next_stop_name;
    std::string tick(const AnnounceInput& in) {
        AnnounceResult r = update(state, in);
        if (r.next_stop) return "Prossima fermata: " + next_stop_name + ".";
        if (r.arrival) return next_stop_name + ".";
        if (r.departure) return spoken_departure(r.departure_min);
        return "";
    }
};

} // namespace omsi::ibis
