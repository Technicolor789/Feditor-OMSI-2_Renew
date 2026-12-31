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
#include "omsi/toscana_vecchia_catalog.hpp"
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
    std::vector<const char*> stops; // printed order, from the epoch PDF
    const char* example_times;      // printed example departures
};

inline bool is_versilia(const std::string& city_lower) {
    return city_lower == "viareggio" || city_lower == "lucca" ||
           city_lower == "camaiore" || city_lower == "pietrasanta" ||
           city_lower == "forte dei marmi" || city_lower == "seravezza" ||
           city_lower == "stazzema" || city_lower == "massarosa" ||
           city_lower == "torre del lago" || city_lower == "bagni di lucca";
}

// Proven routes only: printed period covers the requested year.
inline std::vector<Route> proven_routes(const std::string& city_lower, int year) {
    std::vector<Route> out;
    // Toscana vecchia pack (Ovi 2026-12-30): catalogued facts only,
    // printed period covers the year; originals not republished.
    for (const auto& e : toscana_vecchia::proven_for(city_lower, year))
        out.push_back({e.name, e.operator_name, e.printed_period,
                       e.source_file, {}, "orari nel PDF epoca locale: importali col lettore PDF (periodo stampato)"});
    if (city_lower == "viareggio" && year == 2005) {
        std::vector<Route> full = {
            {"Casoli - Camaiore - Ospedale Versilia - Viareggio", "Lazzi (VaiBus)",
             "14/11/2005 al 30/6/2005 (anomalia come stampata)",
             "https://web.archive.org/web/20060506074329/http://www.lazzi.it/public/documenti/orari%20invernali05/Viareggio%20Casoli%209%202005.pdf",
             {"Tre Scolli", "Casoli", "Casone", "Metato", "Lombrici", "Vado", "Camaiore", "Ponte di Sasso",
              "Bivio Capezzano", "Capezzano FS", "Ospedale Versilia (some trips)", "Lido di Camaiore",
              "Viareggio Marco Polo", "Viareggio p.za Mazzini", "Viareggio p.za D'Azeglio",
              "Viareggio Darsena/Staz. FS (some trips)"},
             "Camaiore 06:14/06:50/07:05 -> Viareggio D'Azeglio 06:55/07:21/07:36"},
            {"Viareggio - Ospedale Versilia - Camaiore - Santa Lucia - La Culla", "Lazzi (VaiBus)",
             "01/09/2005-30/06/2006",
             "https://web.archive.org/web/20060506074226/http://www.lazzi.it/public/documenti/orari%20invernali05/Viareggio%20Ospedale%20La%20Culla%209%202005.pdf",
             {"Viareggio Darsena", "Viareggio p.za D'Azeglio", "Viareggio p.za Mazzini", "Viareggio Marco Polo",
              "Lido di Camaiore", "Ospedale Versilia (some trips)", "Secco Chiesa", "Camaiore (some trips)",
              "Bivio Capezzano", "Capezzano Chiesa", "Capezzano Dogana", "Rotaio", "Oliveto S.Andrea",
              "Monteggiori", "Santa Lucia", "La Culla"},
             "Viareggio Darsena 07:52 -> La Culla 08:49; D'Azeglio 12:55->13:55, 18:00->19:00"}};
        out.insert(out.begin(), full.begin(), full.end());
    }
    return out;
}

inline bool is_toscana(const std::string& city_lower);
inline Verdict verdict_for(const std::string& city_lower, int year, int current_year) {
    if (year > current_year) return Verdict::Red; // future: no timetable exists
    if (!proven_routes(city_lower, year).empty()) return Verdict::Green;
    if (!is_toscana(city_lower)) return Verdict::Red; // no era register for this city: never borrow Toscana operators
    if (is_versilia(city_lower) && year < 1969) return Verdict::Red; // era undocumented
    if (!is_versilia(city_lower) && year < 2000) return Verdict::Red; // predecessor eras before the catalogued years are not documented here
    return Verdict::Yellow; // era may fit, routes to prove from dated PDF
}

inline const char* verdict_label(Verdict v) {
    return v == Verdict::Green ? "VERDE" : (v == Verdict::Yellow ? "GIALLO" : "ROSSO");
}

// Operators of the chosen year (era label). Never shows Autolinee
// Toscane before 2021 or CTT Nord after it.
inline bool is_toscana(const std::string& city_lower) {
    return is_versilia(city_lower) || city_lower == "firenze" || city_lower == "pisa" ||
           city_lower == "livorno" || city_lower == "prato" || city_lower == "pistoia" ||
           city_lower == "siena" || city_lower == "arezzo" || city_lower == "grosseto" ||
           city_lower == "empoli" || city_lower == "massa" || city_lower == "carrara";
}

inline std::string operators_for_year(const std::string& city_lower, int year) {
    // Toscana 2005 (Ovi): epoch operators only, never Autolinee
    // Toscane/CTT Nord. Versilia: VaiBus with CLAP merged in + Lazzi
    // signing the timetables; other basins their predecessors.
    if (year == 2005 && is_versilia(city_lower))
        return "VaiBus (CLAP confluita + Lazzi + C.LU.B.) - Lazzi firma gli orari";
    if (is_versilia(city_lower)) return omsi::versilia::era_for_year(year);
    if (!is_toscana(city_lower)) return "Operatori dell'anno da documentare col PDF datato";
    if (year < 2000) return "Operatori dell'anno da documentare col PDF datato";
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
    if (has("VaiBus")) return year >= 2005 && year <= 2021;
    if (has("CTT Nord")) return year >= 2012 && year <= 2021;
    if (has("CLAP")) return year >= 1969 && year <= 2004; // CLAP a se fino al 2004, poi confluita in VaiBus
    if (has("Lazzi")) return year >= 1919 && year <= 2012;
    // Named Toscana predecessors: before the 2021 regional handover;
    // exact years proven by the PDF. Unknown operators never fit by
    // default (SITA in Versilia was admitted this way: not documented).
    if (has("ATAF") || has("CAP") || has("BluBus") || has("COPIT") || has("Tiemme") ||
        has("SITA") || has("PiuBus") || has("CPT") || has("ATL") || has("RAMA") ||
        has("Etruria") || has("Siena Mobilita"))
        return year >= 2000 && year <= 2021;
    return false;
}


// Wizard line list filter (Ovi screenshot Viareggio 2007): a past
// chosen year replaces the modern GTFS list entirely. Modern lines
// are hidden, never relabelled as that year; only era companies and
// routes proven by a printed PDF period are shown (yellow if none).
inline bool wizard_year_is_historical(int year, int current_year) {
    return year < current_year;
}
inline bool modern_list_visible_for_year(int year, int current_year) {
    return !wizard_year_is_historical(year, current_year);
}

// Plain-language era explanation with true years. Example Viareggio
// 2007: CLAP alone until 2004, from 2005 merged into VaiBus with
// Lazzi and C.LU.B.; Lazzi present (it signs the proven 2005 PDFs).
inline std::string era_note_for_year(const std::string& city_lower, int year) {
    if (is_versilia(city_lower)) {
        if (year >= 1969 && year <= 2004)
            return "CLAP azienda a se (1969-2004) con F.lli Lazzi (dal 1919) accanto. VaiBus non esiste ancora.";
        if (year >= 2005 && year <= 2011)
            return "CLAP fino al 2004 come azienda a se: dal 2005 confluita in VaiBus con Lazzi e C.LU.B. Lazzi presente in questi anni (firma gli orari 2005 provati). CTT Nord non esiste ancora (nasce 2012).";
        if (year >= 2012 && year <= 2020)
            return "CTT Nord/VaiBus dal 2012: CLAP e Lazzi confluiti, non piu aziende a se. Autolinee Toscane non ancora.";
        if (year == 2021)
            return "Transizione: CTT Nord/VaiBus fino al 31/10/2021, Autolinee Toscane dal 1/11/2021.";
        if (year >= 2022)
            return "Autolinee Toscane dal 1/11/2021: CLAP, Lazzi, VaiBus e CTT Nord sono storia, non aziende di oggi.";
        return "Prima del 1969: Lazzi dal 1919, altre aziende Versilia da documentare con fonti datate.";
    }
    if (year >= 2022) return "Autolinee Toscane dal 1/11/2021.";
    if (year == 2021) return "Transizione predecessori -> Autolinee Toscane (1/11/2021).";
    return "Predecessori prima del 1/11/2021: anni esatti provati dal periodo stampato nel PDF, mai inventati.";
}

} // namespace omsi::historical
