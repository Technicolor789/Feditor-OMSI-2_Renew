#pragma once
// Versilia/Lucca operator eras, documented only. No year is invented:
// every boundary below carries its source. Used by the historical
// year+city window to label which operator era a requested year falls in;
// it never proves a line existed that year (green still needs the
// printed service period in the timetable source itself).
//
// Sources (checked 2026-12-30):
// - CLAP founded 1969; in 2005 CLAP + F.lli Lazzi + C.LU.B. formed the
//   VaiBus consortium; absorbed into CTT Nord in 2012.
//   https://it.wikipedia.org/wiki/CLAP
// - Lazzi founded 1919, closed 2012; from 2005 in consortia incl.
//   VaiBus; from 2012 its TPL activities flowed into CTT Nord.
//   https://it.wikipedia.org/wiki/Lazzi
// - CTT Nord founded 2012 (22 Oct 2012), ceased TPL operation
//   1 Nov 2021; through VaiBus it ran Lucca/Viareggio and most of the
//   Lucca province. https://en.wikipedia.org/wiki/Compagnia_Toscana_Trasporti_Nord
// - Autolinee Toscane single regional operator from 1 Nov 2021.
//   https://trasparenza.comune.livorno.it/amministrazione-trasparente/enti-controllati/societa-partecipate/altre-partecipazioni/ctt-nord-srl
// - CAP cooperative history (2006 CTT srl, Sep 2012 conferral to
//   CTT Nord incl. Lucca companies and Lazzi Lucca branch):
//   https://www.cttnord.it/la-cooperativa/P/179
#include <string>

namespace omsi::versilia {

struct Era {
    int from_year;      // inclusive, documented
    int to_year;        // inclusive; 9999 = still current
    const char* operators;
    const char* note;
};

// Lucca/Versilia basin only. SITA and other operators appear in
// neighbouring basins/periods; they are not dated here without a
// Versilia-specific source, so they stay "to document", never guessed.
inline const Era kEras[] = {
    {1969, 2004, "CLAP + F.lli Lazzi",
     "CLAP (1969) main Lucca-province operator; Lazzi (1919) alongside"},
    {2005, 2011, "VaiBus (CLAP + Lazzi + C.LU.B.)",
     "2005 regional lots: CLAP, Lazzi and C.LU.B. in VaiBus consortium"},
    {2012, 2021, "CTT Nord / VaiBus",
     "2012 aggregation into CTT Nord; VaiBus runs Lucca/Viareggio"},
    {2022, 9999, "Autolinee Toscane",
     "single regional operator from 1 Nov 2021 (2021 is transition year)"},
};

// Returns era label for a year, or honest unknown. 2021 is labelled
// transition because the handover date (1 Nov) is inside the year.
inline std::string era_for_year(int year) {
    if (year == 2021)
        return "Transizione CTT Nord/VaiBus -> Autolinee Toscane (1/11/2021)";
    for (const Era& e : kEras)
        if (year >= e.from_year && year <= e.to_year) return e.operators;
    if (year < 1969)
        return "Prima del 1969: operatori da documentare (Lazzi dal 1919, "
               "nessuna era Versilia provata qui)";
    return "Era non documentata";
}

} // namespace omsi::versilia
