// "Linea storica": anno + città + Crea (Ovi's idea, Renew).
// - Operator register for Toscana predecessor operators (domains are search
//   targets, not proof a line existed).
// - Wayback CDX buttons open the archive search in the browser (no scraping,
//   no Google scraping); filetype:pdf queries can be copied.
// - Proven Viareggio 2005 Lazzi facts can be exported as a JSON/CSV sidecar
//   next to the exe/current folder: stops in order, example times, source
//   links and licence note. Original PDFs are never republished.
// - Honest labels: geometry from OSM today, timetable year as proven.
// - Instant System buttons (97 Autolinee Toscane, 110 Autoguidovie AGI
//   Pavia) open current network timetables in the browser only: not proof
//   for a past year, not an automatic GTFS download. STAR Mobility and
//   AddaBus have no verified Instant System number: official sites only.
// - Autoguidovie stop-pole PDF: user types a pole code (example PLT082),
//   validated alphanumeric, browser opens the official current timetable
//   PDF. No scraping; current pole timetable, not historical proof.
#include "ui/map_hub.hpp"
#include "omsi/logger.hpp"
#include "omsi/tile_guard.hpp"
#include <imgui.h>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

namespace omsi::ui::map_hub {
namespace {
struct HistState {
    bool open = false;
    int year = 2005;
    char city[64] = "Viareggio";
    char palina[16] = "PLT082";
    bool searched = false;
    std::string status;
};
HistState& hs() { static HistState s; return s; }
std::string lower(const char* p) {
    std::string s = p ? p : "";
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string url_encode(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += static_cast<char>(c);
        else { char b[4]; std::snprintf(b, sizeof(b), "%%%02X", c); out += b; }
    }
    return out;
}
struct Op { const char* name; std::vector<const char*> domains; };
std::vector<Op> operators_for(const std::string& city) {
    if (city == "viareggio" || city == "lucca") return {{"Lazzi", {"lazzi.it", "lazzibus.it"}}, {"CTT Nord/Vaibus", {"cttnord.it", "lucca.cttnord.it"}}, {"SITA/sitabus", {"sitabus.it"}}, {"Autolinee Toscane", {"at-bus.it"}}};
    if (city == "firenze") return {{"ATAF", {"ataf.net"}}, {"Lazzi", {"lazzi.it"}}, {"SITA/sitabus", {"sitabus.it"}}, {"Autolinee Toscane", {"at-bus.it"}}};
    if (city == "pisa") return {{"CTT Nord/CPT", {"cttnord.it", "pisa.cttnord.it"}}, {"Lazzi", {"lazzi.it"}}, {"Autolinee Toscane", {"at-bus.it"}}};
    if (city == "livorno") return {{"CTT Nord/ATL", {"cttnord.it", "livorno.cttnord.it"}}, {"Autolinee Toscane", {"at-bus.it"}}};
    if (city == "prato") return {{"CAP", {"capautolinee.it"}}, {"CTT Nord", {"cttnord.it"}}, {"Lazzi", {"lazzi.it"}}};
    if (city == "pistoia") return {{"BluBus/COPIT", {"blubus.it"}}, {"CTT Nord", {"cttnord.it"}}, {"Lazzi", {"lazzi.it"}}};
    if (city == "siena") return {{"Siena Mobilita/Tiemme", {"sienamobilita.it", "tiemmespa.it"}}, {"SITA/sitabus", {"sitabus.it"}}};
    if (city == "arezzo") return {{"Etruria Mobilita/Tiemme", {"etruriamobilita.it", "tiemmespa.it"}}, {"Lazzi", {"lazzi.it"}}};
    if (city == "grosseto") return {{"Tiemme/RAMA", {"tiemmespa.it"}}};
    if (city == "empoli") return {{"PiuBus", {"piubus.it"}}, {"SITA/sitabus", {"sitabus.it"}}};
    if (city == "massa" || city == "carrara") return {{"CTT Nord", {"cttnord.it", "massa-carrara.cttnord.it"}}, {"Autolinee Toscane", {"at-bus.it"}}};
    return {{"Autolinee Toscane", {"at-bus.it"}}, {"Lazzi", {"lazzi.it"}}, {"SITA/sitabus", {"sitabus.it"}}};
}
std::string cdx_url(const char* domain, int year, const std::string& city) {
    // Snapshot window year-1..year+2: a 2005 booklet may be snapshotted in
    // 2006 (Lazzi Viareggio). Printed period inside PDF decides the colour.
    return "https://web.archive.org/cdx/search/cdx?url=" + url_encode(std::string(domain) + "/*") +
           "&from=" + std::to_string(year - 1) + "&to=" + std::to_string(year + 2) +
           "&output=json&collapse=digest&filter=mimetype%3Aapplication%2Fpdf&filter=" +
           url_encode("original:.*(?i)" + city + ".*");
}
void open_url(const std::string& url) {
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#else
    (void)url;
#endif
    omsi::log::info("FEDITOR-RENEW historical source opened in browser: " + url);
}
// Autoguidovie pole code: letters/digits only (example PLT082), trimmed
// and upper-cased. Anything else is rejected before building the URL, so
// no query injection and no scraping: the browser opens the official PDF.
bool autoguidovie_palina_url(const char* raw, std::string& url) {
    std::string code;
    for (const char* p = raw; p && *p; ++p) {
        const unsigned char c = static_cast<unsigned char>(*p);
        if (c == ' ' || c == '\t') continue;
        if (!std::isalnum(c)) return false;
        code += static_cast<char>(std::toupper(c));
    }
    if (code.size() < 3 || code.size() > 12) return false;
    url = "https://tools.autoguidovie.it/OrariPaline/infoOrari.aspx?p=" + code;
    return true;
}
bool export_lazzi_sidecar(std::string& where) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path dir = fs::current_path(ec);
    const fs::path json = dir / "feditor_historical_viareggio_2005.json";
    const fs::path csv = dir / "feditor_historical_viareggio_2005_stops.csv";
    std::ofstream j(json, std::ios::binary), c(csv, std::ios::binary);
    if (!j || !c) return false;
    j << "{\n  \"city\":\"Viareggio\",\"year\":2005,\"operator\":\"Lazzi\",\"verdict\":\"green\",\n"
         "  \"honest_note\":\"Geometry OSM today; timetable facts 2005. Original PDFs not republished.\",\n"
         "  \"lines\":[\n"
         "    {\"name\":\"Casoli-Camaiore-Ospedale Versilia-Viareggio\",\"service_printed\":\"14/11/2005 al 30/6/2005 (anomaly as printed)\",\"source\":\"https://web.archive.org/web/20060506074329/http://www.lazzi.it/public/documenti/orari%20invernali05/Viareggio%20Casoli%209%202005.pdf\",\"stops\":[\"Tre Scolli\",\"Casoli\",\"Casone\",\"Metato\",\"Lombrici\",\"Vado\",\"Camaiore\",\"Ponte di Sasso\",\"Bivio Capezzano\",\"Capezzano FS\",\"Ospedale Versilia (some trips)\",\"Lido di Camaiore\",\"Viareggio Marco Polo\",\"Viareggio p.za Mazzini\",\"Viareggio p.za D'Azeglio\",\"Viareggio Darsena/Staz. FS (some trips)\"],\"example\":\"Camaiore 06:14/06:50/07:05 -> Viareggio D'Azeglio 06:55/07:21/07:36\"},\n"
         "    {\"name\":\"Viareggio-Ospedale Versilia-Camaiore-Santa Lucia-La Culla\",\"service_printed\":\"01/9/2005 al 30/6/2006\",\"source\":\"https://web.archive.org/web/20060506074226/http://www.lazzi.it/public/documenti/orari%20invernali05/Viareggio%20Ospedale%20La%20Culla%209%202005.pdf\",\"stops\":[\"Viareggio Darsena\",\"Viareggio p.za D'Azeglio\",\"Viareggio p.za Mazzini\",\"Viareggio Marco Polo\",\"Lido di Camaiore\",\"Ospedale Versilia (some trips)\",\"Secco Chiesa\",\"Camaiore (some trips)\",\"Bivio Capezzano\",\"Capezzano Chiesa\",\"Capezzano Dogana\",\"Rotaio\",\"Oliveto S.Andrea\",\"Monteggiori\",\"Santa Lucia\",\"La Culla\"],\"example\":\"Viareggio Darsena 07:52 -> La Culla 08:49; D'Azeglio 12:55->13:55, 18:00->19:00\"}\n"
         "  ],\"tile_guard\":{\"safe\":400,\"warn\":900,\"block\":1600,\"phase\":100,\"corridor_buffer_m\":600}\n}\n";
    c << "line,stop_order,stop,source_year,note\n";
    const char* lines[2] = {"Casoli-Camaiore-Ospedale Versilia-Viareggio", "Viareggio-Ospedale Versilia-Camaiore-Santa Lucia-La Culla"};
    const std::vector<const char*> stops[2] = {
        {"Tre Scolli","Casoli","Casone","Metato","Lombrici","Vado","Camaiore","Ponte di Sasso","Bivio Capezzano","Capezzano FS","Ospedale Versilia (some trips)","Lido di Camaiore","Viareggio Marco Polo","Viareggio p.za Mazzini","Viareggio p.za D'Azeglio","Viareggio Darsena/Staz. FS (some trips)"},
        {"Viareggio Darsena","Viareggio p.za D'Azeglio","Viareggio p.za Mazzini","Viareggio Marco Polo","Lido di Camaiore","Ospedale Versilia (some trips)","Secco Chiesa","Camaiore (some trips)","Bivio Capezzano","Capezzano Chiesa","Capezzano Dogana","Rotaio","Oliveto S.Andrea","Monteggiori","Santa Lucia","La Culla"}};
    for (int l = 0; l < 2; ++l)
        for (std::size_t i = 0; i < stops[l].size(); ++i)
            c << '"' << lines[l] << "\"," << (i + 1) << ",\"" << stops[l][i] << "\",2005,\"match to OSM stop name; some trips as printed\"\n";
    where = json.string() + " + " + csv.string();
    omsi::log::info("FEDITOR-RENEW historical sidecar exported: " + where);
    return true;
}
} // namespace

void open_historical_create() { hs().open = true; }

void draw_historical_create() {
    auto& s = hs();
    if (!s.open) return;
    ImGui::SetNextWindowSize(ImVec2(620.f, 560.f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Linea storica: anno + città", &s.open)) { ImGui::End(); return; }
    ImGui::TextWrapped("1) Scrivi anno e città.  2) Premi Crea.  3) Verde solo se il periodo stampato nel PDF copre l'anno: niente linee inventate, niente stress.");
    ImGui::Separator();
    ImGui::InputInt("Anno", &s.year);
    if (s.year < 1900) s.year = 1900;
    if (s.year > 2100) s.year = 2100;
    ImGui::InputText("Città", s.city, sizeof(s.city));
    if (ImGui::Button("Crea", ImVec2(-1.f, 34.f))) { s.searched = true; s.status.clear(); }
    if (s.searched) {
        const std::string city = lower(s.city);
        const auto ops = operators_for(city);
        ImGui::Separator();
        if (city == "viareggio" && s.year == 2005) {
            ImGui::TextColored(ImVec4(0.35f, 0.9f, 0.45f, 1.f), "VERDE: Lazzi 2005 provato da PDF");
            ImGui::BulletText("Casoli - Camaiore - Ospedale Versilia - Viareggio");
            ImGui::BulletText("Viareggio - Ospedale Versilia - Camaiore - Santa Lucia - La Culla");
            ImGui::TextWrapped("Fermate in ordine ed esempi orari nel sidecar esportabile. Mappa reale OSM Viareggio (oggi): 36 tile da 300 m. Geometria di oggi, orari 2005.");
            if (ImGui::Button("Esporta orari Lazzi 2005 (JSON + CSV fermate)", ImVec2(-1.f, 32.f))) {
                std::string where;
                s.status = export_lazzi_sidecar(where) ? ("Esportato: " + where) : "Export fallito: cartella non scrivibile.";
            }
        } else {
            ImGui::TextColored(ImVec4(0.95f, 0.8f, 0.3f, 1.f), "GIALLO: cerca PDF datati, poi leggi periodo stampato");
            ImGui::TextWrapped("Se nessun PDF datato esiste: rosso, anni vicini veri mostrati, mai rietichettati.");
        }
        ImGui::SeparatorText("Operatori di quell'anno / Wayback");
        for (const auto& op : ops) {
            ImGui::BulletText("%s", op.name);
            for (const char* d : op.domains) {
                ImGui::SameLine();
                const std::string label = std::string("Wayback ") + d;
                if (ImGui::SmallButton(label.c_str())) open_url(cdx_url(d, s.year, s.city));
            }
        }
        std::string queries;
        for (const auto& op : ops) for (const char* d : op.domains)
            queries += "filetype:pdf " + std::string(s.city) + " site:" + d + "\norari " + s.city + " filetype:pdf site:" + d + "\n";
        queries += "libretto orari " + std::string(s.city) + " " + std::to_string(s.year) + " filetype:pdf\n";
        if (ImGui::Button("Copia query filetype:pdf", ImVec2(-1.f, 30.f))) {
            ImGui::SetClipboardText(queries.c_str());
            s.status = "Query copiate: incollale nel motore di ricerca.";
        }
        ImGui::SeparatorText("GTFS via internet (aggiornato)");
        ImGui::TextWrapped("GTFS ufficiale di oggi = dati di oggi, mai rietichettato come anno storico. Verde solo se il periodo nel feed copre l'anno; per anni passati serve versione archiviata con periodo provato. Download/cache/validazione: tools/gtfs_sources.py");
        if (ImGui::SmallButton("Feed Autolinee Toscane (CC-BY-4.0)"))
            open_url("https://regionetoscana.smartregion.toscana.it/mobility/artifacts/gtfs");
        ImGui::SameLine();
        if (ImGui::SmallButton("Catalogo Mobility Database"))
            open_url("https://mobilitydatabase.org/");
        ImGui::SameLine();
        if (ImGui::SmallButton("Archivio Transitland Toscana"))
            open_url("https://www.transit.land/data/feeds/f-s-lineeregionali");
        if (ImGui::Button("Copia comando GTFS per questa città/anno", ImVec2(-1.f, 30.f))) {
            const std::string cmd = "python tools/gtfs_sources.py list --city " + std::string(s.city) +
                "\npython tools/gtfs_sources.py get at-toscana --year " + std::to_string(s.year) + "\n";
            ImGui::SetClipboardText(cmd.c_str());
            s.status = "Comando GTFS copiato: incollalo nel terminale, nella cartella Feditor.";
        }
        ImGui::SeparatorText("Fonti attuali (Instant System e siti ufficiali)");
        ImGui::TextWrapped("Queste fonti mostrano orari attuali della rete: utile per controllare linee e fermate di oggi, ma NON è una prova storica per un anno passato e NON è un GTFS scaricabile automaticamente. Per l'anno storico servono PDF datati/Wayback o feed archiviati con periodo provato.");
        if (ImGui::SmallButton("97 Autolinee Toscane (Instant System)"))
            open_url("https://sim.97.prod.instant-system.com/it");
        ImGui::SameLine();
        if (ImGui::SmallButton("110 Autoguidovie AGI Pavia (Instant System)"))
            open_url("https://sim.110.prod.instant-system.com/it");
        if (ImGui::SmallButton("STAR Mobility orari (sito ufficiale)"))
            open_url("https://starmobility.it/orari-autobus/");
        ImGui::SameLine();
        if (ImGui::SmallButton("AddaBus (sito ufficiale)"))
            open_url("https://addabus.it/");
        ImGui::TextWrapped("Nota: 110 è la rete AGI di Pavia. Nessun numero Instant System verificato per AGI Milano/linee Z, STAR Mobility o AddaBus: non inventarlo, per loro si apre il sito ufficiale.");
        ImGui::SeparatorText("Autoguidovie: PDF orari singola palina");
        ImGui::TextWrapped("Scrivi il codice palina (esempio PLT082) e apri il PDF ufficiale Autoguidovie con gli orari attuali di quella fermata. Orari attuali della palina: NON è una prova storica per un anno passato. Nessuno scraping: si apre solo il browser.");
        ImGui::InputText("Codice palina Autoguidovie", s.palina, sizeof(s.palina));
        if (ImGui::Button("Apri PDF orari palina Autoguidovie", ImVec2(-1.f, 30.f))) {
            std::string url;
            if (autoguidovie_palina_url(s.palina, url)) open_url(url);
            else s.status = "Codice palina non valido: usa solo lettere e numeri, esempio PLT082.";
        }
        ImGui::Separator();
        ImGui::TextWrapped("Mappa reale: strade, case/strutture, fermate OSM (© OpenStreetMap contributors, ODbL). Anti-crash: sopra 1600 tile generazione bloccata, fasi da 100 tile.");
        if (ImGui::Button("Genera mappa reale da una linea (OSM oggi)", ImVec2(-1.f, 32.f))) {
            s.open = false;
            open_route_import();
        }
        if (!s.status.empty()) ImGui::TextWrapped("%s", s.status.c_str());
    }
    ImGui::End();
}
} // namespace omsi::ui::map_hub
