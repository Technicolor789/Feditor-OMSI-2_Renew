#pragma once
// Versilia cantieri/vivai: procedural equivalents of the user-provided
// Versilia_Cantieri_Vivai_OMSI2 pack (original exemplars, no licence stated,
// binary O3D not redistributed). Placement from real OSM tags only.
#include <string>
#include <vector>
namespace omsi::versilia {
enum class Kind { ShipyardHull, BoatTransport, NurseryGreenhouse, NightShipyard };
struct Placement { Kind kind; double lat, lon; float heading_deg; bool collision; };
inline const char* sco_name(Kind k) {
  switch (k) {
    case Kind::ShipyardHull: return "Versilia_Produzione\\Scafo_Cantiere.sco";
    case Kind::BoatTransport: return "Versilia_Produzione\\Trasporto_Barca.sco";
    case Kind::NurseryGreenhouse: return "Versilia_Produzione\\Serra_Vivaio.sco";
    case Kind::NightShipyard: return "Versilia_Produzione\\Cantiere_Notturno.sco";
  } return "";
}
// OSM tag -> kind; empty = no placement (never invent a yard/nursery).
inline bool kind_for_tags(const std::string& industrial, const std::string& building,
                          const std::string& landuse, Kind& out) {
  if (industrial == "shipyard" || building == "shipyard") { out = Kind::ShipyardHull; return true; }
  if (building == "greenhouse" || landuse == "greenhouse_horticulture" ||
      landuse == "plant_nursery") { out = Kind::NurseryGreenhouse; return true; }
  return false;
}
// Anti-crash caps: max 64 objects/map, min spacing 80 m handled by caller grid.
inline std::vector<Placement> cap(std::vector<Placement> v) {
  if (v.size() > 64) v.resize(64);
  for (auto& p : v) p.collision = false; // nocollision like source pack
  return v;
}
// Night variant rule from source script: days 7/14/21/28, 23:00-23:20.
inline bool night_transport_visible(int day, double seconds) {
  return (day==7||day==14||day==21||day==28) && seconds>=82800 && seconds<84000;
}
} // namespace omsi::versilia
