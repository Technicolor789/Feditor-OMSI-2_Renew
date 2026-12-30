#pragma once
// Historical year -> operators/routes for map creation (Renew, Ovi
// 2026-12-30). Honest traffic light, never relabelled:
//   green  = printed service period in the source covers the year
//   yellow = operator era fits the year, routes still to prove from a
//            dated PDF/Wayback snapshot (snapshot alone is yellow)
//   red    = no data for that year (future, or era not documented)
// Operator eras: Versilia/Lucca from versilia_eras.hpp (CLAP 1969-2004,
// VaiBus 2005-2011, CTT Nord/VaiBus 2012-2021, Autolinee Toscane from
// 1/11/2021). Other Toscana basins: predecessors before 1/11/2021,
// Autolinee Toscane after; exact predecessor years are not invented.
#include "omsi/versilia_eras.hpp"
#include <string>
#include <vector>

namespace omsi::historical {

enum class Verdict { Green, Yellow, Red };

struct Route {
    const char* name;
    const char* operator_name;
    const char* printed_period;
    const char* source;
};

inline bool is_versilia(const std::string& city_lower) {
    return city_lower == "viareggio" || city_lower == "lucca" ||
           city_lower == "camaiore" || city_lower == "pietrasanta" ||
           city_lower == "forte dei marmi" || city_lower == "seravezza" ||
           city_lower == "stazzema" || city_lower == "massarosa" ||
           city_lower == "torre del lago";
}

// Proven routes only: printed period covers the requested year.
inline std::vector<Route> proven_routes(const std::string& city_lower, int year) {
    if (city_lower == "viareggio" && year == 2005)
        return {
            {"Casoli - Camaiore - Ospedale Versilia - Viareggio", "Lazzi",
             "14/11/2005 al 30/6/2005 (anomalia come stampata)",
             "https://web.archive.org/web/20060506074329/http://www.lazzi.it/public/documenti/orari%20invernali05/Viareggio%20Casoli%209%202005.pdf"},
            {"Viareggio - Ospedale Versilia - Camaiore - Santa Lucia - La Culla", "Lazzi",
             "01/09/2005-30/06/2006",
             "https://web.archive.org/web/20060506074226/http://www.lazzi.it/public/documenti/orari%20invernali05/Viareggio%20Ospedale%20La%20Culla%209%202005.pdf"}};
    return {};
}

inline Verdict verdict_for(const std::string& city_lower, int year, int current_year) {
    if (year > current_year) return Verdict::Red; // future: no timetable exists
    if (!proven_routes(city_lower, year).empty()) return Verdict::Green;
    if (is_versilia(city_lower) && year < 1969) return Verdict::Red; // era undocumented
    return Verdict::Yellow; // era may fit, routes to prove from dated PDF
}

inline const char* verdict_label(Verdict v) {
    return v == Verdict::Green ? "VERDE" : (v == Verdict::Yellow ? "GIALLO" : "ROSSO");
}

// Operators of the chosen year (era label). Never shows Autolinee
// Toscane before 2021 or CTT Nord after it.
inline std::string operators_for_year(const std::string& city_lower, int year) {
    if (is_versilia(city_lower)) return omsi::versilia::era_for_year(year);
    if (year == 2021) return "Transizione predecessori -> Autolinee Toscane (1/11/2021)";
    if (year >= 2022) return "Autolinee Toscane";
    if (city_lower == "firenze") return "ATAF / Lazzi / SITA (predecessori, anni da provare col PDF)";
    if (city_lower == "pisa") return "CTT Nord/CPT / Lazzi (predecessori, anni da provare col PDF)";
    if (city_lower == "livorno") return "CTT Nord/ATL (predecessore, anni da provare col PDF)";
    if (city_lower == "prato") return "CAP / CTT Nord / Lazzi (predecessori, anni da provare col PDF)";
    if (city_lower == "pistoia") return "BluBus/COPIT / CTT Nord / Lazzi (predecessori, anni da provare col PDF)";
    if (city_lower == "siena") return "Siena Mobilita/Tiemme / SITA (predecessori, anni da provare col PDF)";
    if (city_lower == "arezzo") return "Etruria Mobilita/Tiemme / Lazzi (predecessori, anni da provare col PDF)";
    if (city_lower == "grosseto") return "Tiemme/RAMA (predecessore, anni da provare col PDF)";
    if (city_lower == "empoli") return "PiuBus / SITA (predecessori, anni da provare col PDF)";
    if (city_lower == "massa" || city_lower == "carrara") return "CTT Nord (predecessore, anni da provare col PDF)";
    return "Operatori dell'anno da documentare col PDF datato";
}

// Is a register operator plausible in that year? Used to filter the
// Wayback search buttons so wrong-era companies are not offered.
inline bool operator_fits_year(const std::string& name, int year) {
    auto has = [&](const char* k) { return name.find(k) != std::string::npos; };
    if (has("Autolinee Toscane")) return year >= 2021;
    if (has("CTT Nord")) return year >= 2012 && year <= 2021;
    if (has("VaiBus") || has("CLAP")) return year >= 1969 && year <= 2011;
    if (has("Lazzi")) return year >= 1919 && year <= 2012;
    // Other predecessors (ATAF/CAP/BluBus/Tiemme/SITA/PiuBus/CPT/ATL):
    // before the 2021 regional handover; exact years proven by the PDF.
    return year <= 2021;
}

} // namespace omsi::historical
