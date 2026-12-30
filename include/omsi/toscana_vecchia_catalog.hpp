#pragma once
// Toscana vecchia example pack (Ovi 2026-12-30, toscana_vecchia.zip:
// 26 timetable PDFs, inspected in sandbox, no binary executed).
// Only facts are catalogued here: line title, operator named in the
// PDF, printed service period, source file name. The original PDFs
// are NOT republished (no licence in the pack); full stop lists and
// times stay in the user's local copies and enter Feditor through
// the PDF reader/import (printed period parsed, sidecar with OK).
//
// Green entries: printed period in the PDF covers start_year..end_year.
// Yellow entries: no printed year period in the PDF (only e.g.
// "Orari Invernali validi fino al 30 Giugno"); PDF metadata dates are
// a hint, never proof, so they are never assigned a year.
#include <string>
#include <vector>

namespace omsi::historical::toscana_vecchia {

struct Entry {
    const char* name;
    const char* operator_name;
    const char* printed_period; // as printed in the PDF
    int start_year;             // 0 = no printed year period (yellow)
    int end_year;
    const char* source_file;    // file name in the user's pack
    std::vector<const char*> cities; // lower-case city keys served
};

inline const std::vector<Entry>& entries() {
    static const std::vector<Entry> es = {
        // --- Lazzi, in vigore 01/9/2005-30/6/2006 (lazzi.it) ---
        {"Bagni di Lucca - Bivio Tereglio - Ceccarello", "Lazzi (VaiBus)",
         "01/9/2005 al 30/6/2006", 2005, 2006,
         "Bagni di Lucca Ceccarello 9 2005.pdf", {"bagni di lucca", "lucca"}},
        {"Bagni di Lucca - S. Cassiano - Montefegatesi", "Lazzi (VaiBus)",
         "01/9/2005 al 30/6/2006", 2005, 2006,
         "Bagni di Lucca Montefegatesi 9 2005.pdf", {"bagni di lucca", "lucca"}},
        {"Bagni di Lucca - Benabbio - Lugliano / Fornoli - Monti di Villa", "Lazzi (VaiBus)",
         "01/9/2005 al 30/6/2006", 2005, 2006,
         "Bagni di Lucca Monti di Villa 9 2005.pdf", {"bagni di lucca", "lucca"}},
        {"Bagni di Lucca - Crasciana - Limano - Vico Alto - Tana a Termini", "Lazzi (VaiBus)",
         "01/9/2005 al 30/6/2006", 2005, 2006,
         "Bagni di Lucca Tana a Termini 9 2005.pdf", {"bagni di lucca", "lucca"}},
        {"Lucca - Fornoli - Bagni di Lucca", "Lazzi (VaiBus)",
         "01/9/2005 al 30/6/2006", 2005, 2006,
         "Lucca Bagni di Lucca 9 2005.pdf", {"lucca", "bagni di lucca"}},
        {"Lucca - S.Martino in Freddana - Orbicciano - Nocchi - Camaiore", "Lazzi (VaiBus)",
         "01/9/2005 al 30/6/2006", 2005, 2006,
         "Lucca Camaiore 9 2005.pdf", {"lucca", "camaiore"}},
        {"Lucca - Loppeglia - Cima Fiano", "Lazzi (VaiBus)",
         "01/9/2005 al 30/6/2006", 2005, 2006,
         "Lucca Cima Fiano 9 2005.pdf", {"lucca"}},
        {"Lucca - Ponte a Moriano - Vinchiana - Piazza di Brancoli", "Lazzi (VaiBus)",
         "01/9/2005 al 30/6/2006", 2005, 2006,
         "Lucca Piazza di Brancoli 9 2005.pdf", {"lucca"}},
        {"Firenze - Lucca - Viareggio - Marina di Carrara (autostrada)", "Lazzi (VaiBus)",
         "01/9/2005 al 30/6/2006", 2005, 2006,
         "firenze lucca autostrada 9 2005.pdf", {"firenze", "lucca", "viareggio", "carrara"}},
        {"Firenze - Pistoia - Montecatini - Traversagna - Lucca", "Lazzi (VaiBus)",
         "01/9/2005 al 30/6/2006", 2005, 2006,
         "firenze traversagna lucca 9 2005.pdf", {"firenze", "pistoia", "lucca"}},
        // --- Lazzi 2005 spring / 2006 editions ---
        {"Aeroporto - Pisa - Lucca", "Lazzi (VaiBus)",
         "30/3/2005 al 30/6/2005", 2005, 2005,
         "lucca pisa 4 2005.pdf", {"pisa", "lucca"}},
        {"Firenze - Pistoia - Montecatini - Traversagna - Lucca", "Lazzi (VaiBus)",
         "13/3/2006 al 30/6/2006", 2006, 2006,
         "Firenze Traversagna Lucca 9 2005 (1).pdf", {"firenze", "pistoia", "lucca"}},
        {"Aeroporto - Pisa - Lucca (Nuova Edizione estate)", "Lazzi (VaiBus)",
         "01/07/2006 al 31/08/2006", 2006, 2006,
         "Lucca-Pisa-Pisa Aeroporto.pdf", {"pisa", "lucca"}},
        {"Firenze - Pistoia - Montecatini - Traversagna - Lucca", "Lazzi (VaiBus)",
         "01/9/2006 al 30/6/2007", 2006, 2007,
         "FI-Pistoia-M.catini-Trav.-LU.pdf", {"firenze", "pistoia", "lucca"}},
        {"Lucca - Pisa - Aeroporto", "Lazzi (VaiBus)",
         "01/9/2006 al 30/6/2007", 2006, 2007,
         "Lucca-Pisa Aeroporto.pdf", {"lucca", "pisa"}},
        {"Aeroporto - Pisa - Lucca", "Lazzi (VaiBus)",
         "01/9/2006 al 30/6/2007", 2006, 2007,
         "piasaeroporto-pisa-lucca.pdf", {"pisa", "lucca"}},
        // --- 2007: Lazzi summer + VaiBus (vaibus.it) ---
        {"Firenze - Lucca DD - Viareggio - Marina di Carrara", "Lazzi (VaiBus)",
         "01/7/2007 al 31/8/2007", 2007, 2007,
         "Firenze-Lucca DD-Viareggio-M.Carrara.pdf", {"firenze", "lucca", "viareggio", "carrara"}},
        {"Pietrasanta - Viareggio - Pisa - Aeroporto", "VaiBus",
         "01/9/2007 al 30/6/2008", 2007, 2008,
         "Pietrasanta-Viareggio-Pisa Aeroporto.pdf", {"pietrasanta", "viareggio", "pisa"}},
        // --- Yellow: no printed year period, never assigned a year ---
        {"Linea Cimiteri Viareggio C233 (festivo)", "azienda non stampata nel PDF",
         "Orari Invernali validi dal 1 Settembre al 31 Luglio (anno non stampato)", 0, 0,
         "33.pdf", {"viareggio"}},
        {"DD Lucca - A11 - Aeroporto Peretola - Firenze CR002", "CTT / TT (azienda esercente stampata)",
         "Orari Invernali validi fino al 30 Giugno (anno non stampato)", 0, 0,
         "DD_Lucca-Firenze.pdf", {"lucca", "firenze"}},
        {"E26 Pietrasanta - Fiumetto - Ospedale - Viareggio - Massarosa (472)", "azienda non stampata nel PDF",
         "anno non stampato nel PDF", 0, 0,
         "E26_E.pdf", {"pietrasanta", "viareggio", "massarosa"}},
        {"E27 Camaiore - Capezzano Pianore - Lido di Camaiore - Viareggio CP535", "azienda non stampata nel PDF",
         "Orari Invernali validi fino al 30 Giugno (anno non stampato)", 0, 0,
         "E27 - Camaiore-Capezzano Pianore-Lido di Camaiore-Viareggio.pdf", {"camaiore", "viareggio"}},
        {"E28 Viareggio - Ospedale Versilia - Capezzano Pianore - Santa Lucia - La Culla CK545", "CLUB (azienda esercente stampata)",
         "Orari Invernali validi fino al 30 Giugno (anno non stampato)", 0, 0,
         "E28.pdf", {"viareggio", "camaiore"}},
        {"Firenze - Lucca - Viareggio - Forte dei Marmi - Marina di Carrara (Extraurbano)", "azienda non stampata nel PDF",
         "anno non stampato nel PDF", 0, 0,
         "Linea Extr - Firenze-Lucca-Viareggio-F.Marmi-Marina di Carrara.pdf",
         {"firenze", "lucca", "viareggio", "forte dei marmi", "carrara"}},
    };
    return es;
}

// Proven (green) catalog routes for a city/year: printed period
// covers the year. The two Viareggio 2005 Lazzi PDFs of the pack are
// already in historical_year.hpp with full stops, so they are not
// duplicated here.
inline std::vector<Entry> proven_for(const std::string& city_lower, int year) {
    std::vector<Entry> out;
    for (const auto& e : entries()) {
        if (e.start_year == 0 || year < e.start_year || year > e.end_year) continue;
        for (const char* c : e.cities)
            if (city_lower == c) { out.push_back(e); break; }
    }
    return out;
}

// Yellow examples for a city: real old timetables without a printed
// year period. Shown as "da provare", never as that year's routes.
inline std::vector<Entry> undated_for(const std::string& city_lower) {
    std::vector<Entry> out;
    for (const auto& e : entries()) {
        if (e.start_year != 0) continue;
        for (const char* c : e.cities)
            if (city_lower == c) { out.push_back(e); break; }
    }
    return out;
}

} // namespace omsi::historical::toscana_vecchia
