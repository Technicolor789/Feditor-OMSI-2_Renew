#pragma once
// Placement hook for Versilia cantieri/vivai: turns tagged OSM sites
// into a capped placement plan the map generator consumes. Only real
// tags place objects; nothing is invented without a tag. Binary O3D
// pack stays user-installed (no licence written in the pack).
#include <string>
#include <vector>

namespace omsi::versilia {

inline constexpr int kMaxCantieriObjects = 64;

struct TaggedSite {
    std::string name;
    std::string industrial;   // e.g. "shipyard"
    std::string building;     // e.g. "shipyard", "greenhouse"
    std::string landuse;      // greenhouse_horticulture, plant_nursery
    double lat = 0, lon = 0;
    bool space_ok = false;
};

struct Placement {
    std::string sco;          // pack-relative .sco name
    std::string site_name;
    double lat = 0, lon = 0;
    bool nocollision = true;
};

inline std::vector<Placement> placement_plan(
    const std::vector<TaggedSite>& sites, int day_of_month, int minute) {
    std::vector<Placement> out;
    bool night_transport =
        (day_of_month==7||day_of_month==14||day_of_month==21||day_of_month==28) &&
        minute >= 23*60 && minute <= 23*60+20;
    for (const TaggedSite& s : sites) {
        if ((int)out.size() >= kMaxCantieriObjects) break;
        if (!s.space_ok) continue;
        const char* sco = nullptr;
        if (s.industrial=="shipyard" || s.building=="shipyard")
            sco = night_transport ? "Versilia_Produzione\\Trasporto_Barca.sco"
                                  : "Versilia_Produzione\\Scafo_Cantiere.sco";
        else if (s.building=="greenhouse" ||
                 s.landuse=="greenhouse_horticulture" ||
                 s.landuse=="plant_nursery")
            sco = "Versilia_Produzione\\Serra_Vivaio.sco";
        if (!sco) continue; // untagged: no invented cantiere/vivaio
        out.push_back(Placement{sco, s.name, s.lat, s.lon, true});
    }
    return out;
}

} // namespace omsi::versilia
