#pragma once
// R7 clean rewrite: vehicle blocks + virtual driver duties + AVM rows
// + announcement catalogue (text only, no SAPI/WAV execution here).
// Driver split rule from R7: break only at same stop point with at
// least 5 min gap, after 240 min driving or 360 min presence target.
// Game planning only: never certifies real rest/work rules.
#include <algorithm>
#include <string>
#include <vector>

namespace omsi::duty {

struct Trip {
    std::string id, line, from_stop, to_stop, depot;
    int depart_min = 0, arrive_min = 0; // may exceed 1440
    bool empty_run = false;
    std::string provenance; // "GTFS adattato" / "orario simulato"
};

struct DriverDuty {
    std::vector<int> trip_idx;
    int driving_min = 0, presence_min = 0;
};

inline std::vector<DriverDuty> split_drivers(const std::vector<Trip>& trips) {
    std::vector<DriverDuty> out;
    if (trips.empty()) return out;
    DriverDuty cur; cur.trip_idx.push_back(0);
    int start = trips[0].depart_min;
    cur.driving_min = std::max(0, trips[0].arrive_min - trips[0].depart_min);
    cur.presence_min = cur.driving_min;
    for (size_t i = 1; i < trips.size(); ++i) {
        const Trip& prev = trips[i - 1];
        const Trip& t = trips[i];
        int gap = t.depart_min - prev.arrive_min;
        bool same_point = t.from_stop == prev.to_stop && !t.from_stop.empty();
        bool over = cur.driving_min >= 240 || cur.presence_min >= 360;
        if (same_point && gap >= 5 && over) {
            out.push_back(cur);
            cur = DriverDuty{}; start = t.depart_min;
        }
        cur.trip_idx.push_back((int)i);
        cur.driving_min += std::max(0, t.arrive_min - t.depart_min);
        cur.presence_min = t.arrive_min - start;
    }
    out.push_back(cur);
    return out;
}

struct Announcement {
    std::string channel; // ESTERNO / INTERNO
    std::string text_it;
    std::string wav_ref; // catalogue reference only, not generated here
    bool deviated = false;
};
// Deviated variant only when the trip itself was actually modified by
// an unambiguous official-alert simulation (see auto_area_events).
inline Announcement external_announcement(const Trip& t, bool trip_modified) {
    Announcement a; a.channel = "ESTERNO"; a.deviated = trip_modified;
    a.text_it = "Linea " + t.line + " per " + t.to_stop +
                (trip_modified ? ", percorso deviato" : "") + ".";
    a.wav_ref = "Annunci_Feditor/" + t.line + "_esterno.wav";
    return a;
}

} // namespace omsi::duty
