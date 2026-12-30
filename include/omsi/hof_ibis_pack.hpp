#pragma once
// R8 clean rewrite: HOF/IBIS catalogue data. Codes are synthetic,
// assigned by the generator, never official operator codes. No file
// copying into installed buses here, no SAPI/WAV generation: this is
// the data contract the exporter/UI consume.
#include <set>
#include <string>
#include <vector>

namespace omsi::hof {

struct IbisEntry {
    std::string line_code;   // 3 digits, synthetic
    std::string route_code;  // 2 digits, synthetic
    std::string terminus;
    std::vector<std::string> stops;
    bool synthetic = true;
};

// Assign unique synthetic codes; exhausted combinations are skipped,
// never duplicated (R8 rule).
inline std::vector<IbisEntry> assign_codes(
    const std::vector<IbisEntry>& wanted) {
    std::vector<IbisEntry> out;
    std::set<std::string> used;
    int next_line = 1;
    for (IbisEntry e : wanted) {
        bool placed = false;
        for (int route = 1; route <= 99 && !placed; ++route) {
            std::string lc = std::to_string(next_line);
            while (lc.size() < 3) lc = "0" + lc;
            std::string rc = std::to_string(route);
            while (rc.size() < 2) rc = "0" + rc;
            if (used.insert(lc + "/" + rc).second) {
                e.line_code = lc; e.route_code = rc; e.synthetic = true;
                out.push_back(e); placed = true;
            }
        }
        if (placed) ++next_line;
        if (next_line > 999) break; // exhausted: stop, no duplicates
    }
    return out;
}

// Windows-safe announcement file name; empty result means keep the
// numbered WAV and warn in the report (R8 rule).
inline std::string safe_announcement_name(const std::string& stop) {
    if (stop.empty()) return "";
    for (char c : stop)
        if (c=='<'||c=='>'||c==':'||c=='"'||c=='/'||c=='\\'||c=='|'||
            c=='?'||c=='*'|| (unsigned char)c < 32) return "";
    return stop + ".wav";
}

} // namespace omsi::hof
