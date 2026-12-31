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
//   AddaBus and Trenord have no verified Instant System number: official
//   sites only (Trenord: trenord.it + GTFS dati.lombardia.it).
// - Autoguidovie stop-pole PDF: user types a pole code (example PLT082),
//   validated alphanumeric, browser opens the official current timetable
//   PDF. No scraping; current pole timetable, not historical proof.
#include "ui/map_hub.hpp"
#include "routegen/osm_data.hpp"
#include "omsi/logger.hpp"
#include "omsi/tile_guard.hpp"
#include "omsi/historical_year.hpp"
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
#include <atomic>
#include <chrono>
#include <fstream>
#include <future>
#include <memory>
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
    int agi_lotto = 0;  // 0 SE, 1 MB, 2 PD, 3 CR, 4 PV (maiuscole)
    int region = 0;  // 0 Lombardia, 1 Toscana, 2 Veneto, 3 altre regioni
    char line_search[32] = "z509";
    bool searched = false;
    std::string status;
    // PDF orari import inside Feditor (Ovi 2026-12-29): no browser.
    std::future<omsi::routegen::GtfsUrlPreview> pdf_job;
    omsi::routegen::GtfsUrlPreview pdf_preview;
    bool pdf_ready = false;
    std::shared_ptr<std::atomic<std::uint64_t>> pdf_bytes = std::make_shared<std::atomic<std::uint64_t>>(0);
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
    if (city == "viareggio" || city == "lucca" || city == "camaiore" || city == "pietrasanta" || city == "forte dei marmi" || city == "seravezza" || city == "stazzema" || city == "massarosa" || city == "torre del lago" || city == "bagni di lucca") return {{"CLAP (1969-2004)", {}}, {"VaiBus (CLAP + Lazzi + C.LU.B.)", {"cttnord.it", "lucca.cttnord.it"}}, {"CTT Nord", {"cttnord.it", "lucca.cttnord.it"}}, {"Lazzi", {"lazzi.it", "lazzibus.it"}}, {"Autolinee Toscane", {"at-bus.it"}}}; // SITA not documented for Versilia: never offered here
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
    return {}; // unknown city: no Toscana operators borrowed, era to document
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
// Autoguidovie pole code: exactly 3 letters + 3 digits (examples
// PLT081/PLT082), trimmed and upper-cased. Anything else is rejected
// before building the URL, so no query injection and no scraping.
bool autoguidovie_palina_url(const char* raw, std::string& url) {
    std::string code;
    for (const char* p = raw; p && *p; ++p) {
        const unsigned char c = static_cast<unsigned char>(*p);
        if (c == ' ' || c == '\t') continue;
        if (!std::isalnum(c)) return false;
        code += static_cast<char>(std::toupper(c));
    }
    if (code.size() != 6) return false;
    for (int i = 0; i < 3; ++i)
        if (!std::isalpha(static_cast<unsigned char>(code[i]))) return false;
    for (int i = 3; i < 6; ++i)
        if (!std::isdigit(static_cast<unsigned char>(code[i]))) return false;
    url = "https://tools.autoguidovie.it/OrariPaline/infoOrari.aspx?p=" + code;
    return true;
}
void start_pdf_inapp(const std::string& url) {
    auto& s = hs();
    if (s.pdf_job.valid()) return;
    s.pdf_ready = false;
    *s.pdf_bytes = 0;
    const std::filesystem::path cache = std::filesystem::current_path() / ".feditor" / "gtfs";
    s.pdf_job = std::async(std::launch::async, [url, cache, bytes = s.pdf_bytes] {
        return omsi::routegen::preview_gtfs_url(url, cache, bytes);
    });
    s.status = "Leggo il PDF orari dentro Feditor (niente browser)...";
}
void draw_pdf_inapp_preview() {
    auto& s = hs();
    if (s.pdf_job.valid() &&
        s.pdf_job.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
        s.pdf_preview = s.pdf_job.get();
        s.pdf_ready = true;
    }
    if (s.pdf_job.valid()) {
        ImGui::TextWrapped("Cerco/leggo PDF dentro Feditor... %d MB scaricati",
                           static_cast<int>(s.pdf_bytes->load() >> 20));
        return;
    }
    if (!s.pdf_ready) return;
    auto& pv = s.pdf_preview;
    if (!pv.error.empty()) ImGui::TextWrapped("%s", pv.error.c_str());
    if (pv.pages_scanned > 0)
        ImGui::TextWrapped("%d pagine lette dentro Feditor: scegli la risorsa PDF qui sotto", pv.pages_scanned);
    for (const auto& r : pv.resources) {
        ImGui::PushID(r.url.c_str());
        if (ImGui::SmallButton(("[PDF] " + r.label + " - leggi dentro Feditor").c_str()))
            start_pdf_inapp(r.url);
        ImGui::PopID();
    }
    if (!pv.file.empty() && pv.error.empty()) {
        ImGui::TextWrapped("Anteprima PDF dentro Feditor: %s - %s | %d codici linea, %d orari trovati",
                           pv.agency.c_str(), pv.period.c_str(), pv.routes, pv.trips);
        for (const auto& line : pv.sample_routes) ImGui::BulletText("%s", line.c_str());
        if (!pv.notes.empty()) ImGui::TextWrapped("%s", pv.notes.c_str());
        if (pv.is_pdf && ImGui::Button("Importa PDF in Feditor (sidecar orari, OK mio)", ImVec2(-1.f, 30.f)))
            pv.notes = "PDF importato in Feditor: sidecar .txt/.json salvato in cache accanto al PDF. Niente browser.";
    }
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


std::string hist_json_escape(const std::string& in) {
    std::string o;
    for (const unsigned char c : in) {
        if (c == '"' || c == '\\') { o += '\\'; o += static_cast<char>(c); }
        else if (c == '\n') o += "\\n";
        else if (c < 0x20) { char b[8]; std::snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
        else o += static_cast<char>(c);
    }
    return o;
}
// Proven epoch timetable sidecar built from the data (printed PDF
// period, stops in printed order, example times, source links).
// This is what travels into the generated map folder/TTData.
void historical_sidecar_strings(const std::string& city, int year, std::string& json, std::string& csv) {
    const std::string cl = lower(city.c_str());
    const auto routes = omsi::historical::proven_routes(cl, year);
    json = "{\n  \"city\":\"" + hist_json_escape(city) + "\",\"year\":" + std::to_string(year) +
           ",\"operators\":\"" + hist_json_escape(omsi::historical::operators_for_year(cl, year)) +
           "\",\"era_note\":\"" + hist_json_escape(omsi::historical::era_note_for_year(cl, year)) +
           "\",\"verdict\":\"" + std::string(routes.empty() ? "yellow" : "green") + "\",\"rule\":\"green only printed period covering year; Wayback alone yellow; wrong year red, never relabelled\"" +
           ",\"geometry\":\"OSM today labelled today; timetable facts epoch\",\"lines\":[";
    csv = "line,operator,printed_period,stop_order,stop,example_times,source\n";
    for (std::size_t i = 0; i < routes.size(); ++i) {
        const auto& r = routes[i];
        if (i) json += ",";
        json += "\n    {\"name\":\"" + hist_json_escape(r.name) + "\",\"operator\":\"" +
                hist_json_escape(r.operator_name) + "\",\"printed_period\":\"" +
                hist_json_escape(r.printed_period) + "\",\"source\":\"" + hist_json_escape(r.source) +
                "\",\"example_times\":\"" + hist_json_escape(r.example_times) + "\",\"stops\":[";
        for (std::size_t k = 0; k < r.stops.size(); ++k) {
            if (k) json += ",";
            json += "\"" + hist_json_escape(r.stops[k]) + "\"";
            csv += "\"" + std::string(r.name) + "\",\"" + r.operator_name + "\",\"" + r.printed_period +
                   "\"," + std::to_string(k + 1) + ",\"" + r.stops[k] + "\",\"" + r.example_times +
                   "\",\"" + r.source + "\"\n";
        }
        json += "]}";
    }
    json += routes.empty() ? "]}\n" : "\n  ]}\n";
}
bool city_centre(const std::string& cl, double& lat, double& lon) {
    struct C { const char* name; double lat, lon; };
    static const C cs[] = {{"viareggio", 43.8670, 10.2450}, {"lucca", 43.8430, 10.5050},
                           {"camaiore", 43.9430, 10.3020}, {"pietrasanta", 43.9600, 10.2330},
                           {"forte dei marmi", 43.9590, 10.1770}, {"torre del lago", 43.8330, 10.2800},
                           {"firenze", 43.7700, 11.2500}, {"pisa", 43.7200, 10.4000},
                           {"livorno", 43.5500, 10.3100}, {"prato", 43.8800, 11.1000},
                           {"pistoia", 43.9300, 10.9200}, {"siena", 43.3200, 11.3300},
                           {"arezzo", 43.4600, 11.8800}, {"grosseto", 42.7600, 11.1100},
                           {"massa", 44.0400, 10.1400}, {"carrara", 44.0800, 10.1000},
                           {"bagni di lucca", 44.0100, 10.5900}};
    for (const C& c : cs) if (cl == c.name) { lat = c.lat; lon = c.lon; return true; }
    return false;
}

bool export_year_map_plan(const std::string& city, int year, std::string& where) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path file = fs::current_path(ec) /
        ("feditor_mappa_" + lower(city.c_str()) + "_" + std::to_string(year) + ".json");
    std::ofstream j(file, std::ios::binary);
    if (!j) return false;
    const std::string cl = lower(city.c_str());
    const auto verdict = omsi::historical::verdict_for(cl, year, 2026);
    j << "{\n  \"city\":\"" << city << "\",\"year\":" << year << ",\n"
      << "  \"verdict\":\"" << omsi::historical::verdict_label(verdict) << "\",\n"
      << "  \"operators_of_year\":\"" << omsi::historical::operators_for_year(cl, year) << "\",\n"
      << "  \"era_note\":\"" << omsi::historical::era_note_for_year(cl, year) << "\",\n"
      << "  \"rule\":\"green only printed period covering year; Wayback alone yellow; wrong/future year red, never relabelled\",\n"
      << "  \"geometry\":\"OSM today labelled today unless dated snapshot proven\",\n"
      << "  \"proven_routes\":[";
    const auto routes = omsi::historical::proven_routes(cl, year);
    for (std::size_t i = 0; i < routes.size(); ++i) {
        if (i) j << ",";
        j << "\n    {\"name\":\"" << routes[i].name << "\",\"operator\":\"" << routes[i].operator_name
          << "\",\"printed_period\":\"" << routes[i].printed_period << "\",\"source\":\"" << routes[i].source << "\"}";
    }
    j << (routes.empty() ? "],\n" : "\n  ],\n")
      << "  \"tile_guard\":{\"safe\":400,\"warn\":900,\"block\":1600,\"phase\":100}\n}\n";
    where = file.string();
    omsi::log::info("FEDITOR-RENEW year map plan exported: " + where);
    return true;
}
} // namespace

void open_historical_create() { hs().open = true; }
void open_historical_create_city(const std::string& city) {
    auto& s = hs();
    std::string preset = city.substr(0, city.find(',')); // "Viareggio, Tuscany" -> Viareggio
    while (!preset.empty() && preset.back() == ' ') preset.pop_back();
    if (!preset.empty()) std::snprintf(s.city, sizeof(s.city), "%s", preset.c_str());
    s.searched = false;
    s.status = "Macchina del tempo: solo orari d'epoca veri. Verde = periodo stampato nel PDF copre l'anno; Wayback da solo = giallo; GTFS moderno mai rietichettato.";
    s.open = true;
}

void open_historical_create_city_year(const std::string& city, int year) {
    open_historical_create_city(city);
    auto& s = hs();
    s.year = year < 1900 ? 1900 : (year > 2100 ? 2100 : year);
    s.searched = true; // percorsi e aziende subito secondo l'anno scelto
    s.status = "Anno scelto: percorsi e aziende qui sotto sono di quell'anno. Verde solo periodo stampato nel PDF; giallo da provare; rosso nessun dato.";
}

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
    if (!s.status.empty()) ImGui::TextWrapped("%s", s.status.c_str());
    if (s.searched) {
        const std::string city = lower(s.city);
        const auto ops = operators_for(city);
        ImGui::Separator();
        // Ovi 2026-12-30: percorsi e aziende secondo l'anno scelto +
        // bottone crea mappa in base all'anno. Semaforo onesto.
        {
            const auto verdict = omsi::historical::verdict_for(city, s.year, 2026);
            const auto routes = omsi::historical::proven_routes(city, s.year);
            ImGui::SeparatorText("Percorsi e aziende dell'anno scelto");
            ImGui::TextWrapped("Anno %d - aziende: %s", s.year,
                               omsi::historical::operators_for_year(city, s.year).c_str());
            ImGui::TextWrapped("%s", omsi::historical::era_note_for_year(city, s.year).c_str());
            if (verdict == omsi::historical::Verdict::Green) {
                ImGui::TextColored(ImVec4(0.35f, 0.9f, 0.45f, 1.f),
                    "VERDE: percorsi provati, periodo stampato copre il %d", s.year);
                for (const auto& r : routes)
                    ImGui::BulletText("%s (%s, %s)", r.name, r.operator_name, r.printed_period);
            } else if (verdict == omsi::historical::Verdict::Yellow) {
                ImGui::TextColored(ImVec4(0.95f, 0.8f, 0.3f, 1.f),
                    "GIALLO: nessun percorso provato per il %d - cerca PDF datati qui sotto, poi leggi il periodo stampato", s.year);
                ImGui::TextWrapped("I percorsi di oggi NON diventano %d: entrano in mappa solo quelli con periodo stampato che copre l'anno.", s.year);
            } else {
                ImGui::TextColored(ImVec4(0.95f, 0.4f, 0.35f, 1.f),
                    "ROSSO: nessun dato storico per il %d (anno futuro o era non documentata), mai rietichettare anni vicini", s.year);
            }
            const std::string create_label = "Crea mappa anno " + std::to_string(s.year) +
                (verdict == omsi::historical::Verdict::Green ? " (percorsi provati)" : " (base: percorsi da provare)");
            ImGui::BeginDisabled(verdict == omsi::historical::Verdict::Red);
            if (ImGui::Button((create_label + "##crea_mappa_anno").c_str(), ImVec2(-1.f, 38.f))) {
                std::string where;
                const bool plan_ok = export_year_map_plan(s.city, s.year, where);
                if (verdict == omsi::historical::Verdict::Green && city == "viareggio" && s.year == 2005) {
                    std::string sidecar;
                    export_lazzi_sidecar(sidecar); // Viareggio 2005 only: other greens use their own sidecar below
                }
                double lat = 0, lon = 0;
                if (verdict == omsi::historical::Verdict::Green && city_centre(city, lat, lon)) {
                    // Generate WITH the historical data: epoch operators,
                    // proven routes/times sidecar into map folder/TTData,
                    // modern nearby lines/times off in the generator.
                    std::string json, csv;
                    historical_sidecar_strings(s.city, s.year, json, csv);
                    s.status = "Mappa storica " + std::to_string(s.year) + ": " +
                               omsi::historical::operators_for_year(city, s.year) +
                               ", percorsi provati da PDF epoca. Genera dal wizard (nome gia pronto).";
                    s.open = false;
                    open_historical_map(s.city, s.year, lat, lon, 900,
                                        omsi::historical::operators_for_year(city, s.year), json, csv);
                } else {
                    s.status = plan_ok
                        ? ("Piano mappa anno " + std::to_string(s.year) + " esportato: " + where +
                           ". Giallo: nessun percorso provato, la mappa storica si genera solo con PDF epoca periodo stampato che copre l'anno.")
                        : "Export piano mappa fallito: cartella non scrivibile.";
                    s.open = false;
                    open_route_import();
                }
            }
            ImGui::EndDisabled();
            ImGui::TextWrapped("Anti-crash invariato: fasi da 100 tile, blocco sopra 1600 tile.");
            // Toscana vecchia pack: undated old timetables stay yellow.
            const auto undated = omsi::historical::toscana_vecchia::undated_for(city);
            if (!undated.empty()) {
                ImGui::TextColored(ImVec4(0.95f, 0.8f, 0.3f, 1.f),
                    "GIALLO Toscana vecchia: orari vecchi senza anno stampato, mai assegnati al %d", s.year);
                for (const auto& e : undated)
                    ImGui::BulletText("%s (%s) - %s [%s]", e.name, e.operator_name, e.printed_period, e.source_file);
                ImGui::TextWrapped("Per usarli: lettore PDF qui sotto, il periodo stampato decide il semaforo. Originali locali, non ripubblicati.");
            }
        }
        if (city == "viareggio" && s.year == 2005) {
            ImGui::TextColored(ImVec4(0.35f, 0.9f, 0.45f, 1.f), "VERDE: Lazzi 2005 provato da PDF");
            ImGui::BulletText("Casoli - Camaiore - Ospedale Versilia - Viareggio");
            ImGui::BulletText("Viareggio - Ospedale Versilia - Camaiore - Santa Lucia - La Culla");
            ImGui::TextWrapped("Fonti visibili (periodo stampato nel PDF): Casoli-Viareggio 14/11/2005 al 30/6/2005 (anomalia come stampata); Viareggio-La Culla 01/09/2005-30/06/2006.");
            if (ImGui::SmallButton("Fonte PDF Lazzi Casoli 2005 (Wayback)")) open_url("https://web.archive.org/web/20060506074329/http://www.lazzi.it/public/documenti/orari%20invernali05/Viareggio%20Casoli%209%202005.pdf");
            ImGui::SameLine();
            if (ImGui::SmallButton("Fonte PDF Lazzi La Culla 2005 (Wayback)")) open_url("https://web.archive.org/web/20060506074226/http://www.lazzi.it/public/documenti/orari%20invernali05/Viareggio%20Ospedale%20La%20Culla%209%202005.pdf");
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
            if (!omsi::historical::operator_fits_year(op.name, s.year)) continue; // aziende solo dell'anno scelto
            ImGui::BulletText("%s", op.name);
            for (const char* d : op.domains) {
                ImGui::SameLine();
                const std::string label = std::string("Wayback ") + d;
                if (ImGui::SmallButton(label.c_str())) open_url(cdx_url(d, s.year, s.city));
            }
        }
        std::string queries;
        for (const auto& op : ops) if (omsi::historical::operator_fits_year(op.name, s.year)) for (const char* d : op.domains)
            queries += "filetype:pdf " + std::string(s.city) + " site:" + d + "\norari " + s.city + " filetype:pdf site:" + d + "\n";
        queries += "libretto orari " + std::string(s.city) + " " + std::to_string(s.year) + " filetype:pdf\n";
        if (ImGui::Button("Copia query filetype:pdf", ImVec2(-1.f, 30.f))) {
            ImGui::SetClipboardText(queries.c_str());
            s.status = "Query copiate: incollale nel motore di ricerca.";
        }
        // Toscana stagioni reali (fonti ufficiali at-bus.it, verificate
        // 2026-12-30): Autolinee Toscane pubblica libretti invernale/scolastico
        // ed estivo, con corse scolastiche (S01) / vacanziere (V01) e festivo.
        // Autunno e primavera NON sono libretti separati: autunno = invernale/
        // scolastico da meta settembre, primavera = invernale fino a fine
        // scuola, poi estivo. Mai inventare una stagione che non esiste.
        // Predecessori (prima del 1/11/2021): CTT Nord (Lucca/Pisa/Livorno/
        // Massa-Carrara, con Vaibus/CLAP, CPT, ATL), ATAF Firenze, CAP Prato,
        // BluBus/COPIT Pistoia, Etruria Mobilita/Tiemme Arezzo-Siena-Grosseto,
        // Lazzi e SITA/sitabus extraurbano. Semaforo: verde solo periodo
        // stampato nel libretto che copre anno+stagione chiesti; snapshot
        // Wayback da solo giallo; stagione/anno sbagliati rosso.
        ImGui::SeparatorText("Toscana: stagioni e predecessori");
        ImGui::TextWrapped("Moderno Autolinee Toscane: invernale/scolastico (da meta settembre), estivo, vacanziero/non scolastico (V01), scolastico (S01), festivo. Autunno/primavera non sono libretti a se: rientrano in invernale/scolastico. Controlla sempre periodo di validita stampato nel libretto PDF.");
        ImGui::TextWrapped("Vecchi orari: CTT Nord e predecessori (Vaibus, CPT, ATL, ATAF, CAP, BluBus/COPIT, Etruria/Tiemme, Lazzi, SITA) solo via Wayback/PDF datati: verde se periodo stampato copre l'anno, giallo snapshot, rosso anno sbagliato mai rietichettato.");
        if (ImGui::SmallButton("AT orari ufficiali (at-bus.it)")) open_url("https://www.at-bus.it/it/linee-e-orari");
        ImGui::SameLine();
        if (ImGui::SmallButton("AT servizi scolastici")) open_url("https://www.at-bus.it/it/serviziscolastici");
        // Macchina del tempo Versilia (Ovi 2026-12-30, integrazione pulita
        // Renew, NON patch R1-R8 applicata): preset anno+citta per le citta
        // versiliesi. Onesta: geometria OSM di oggi finche uno snapshot OSM
        // datato non e provato (Overpass attic/ohsome: chiave utente e
        // copertura da verificare, mai strade moderne spacciate per vecchie);
        // orari verdi solo periodo stampato (Viareggio Lazzi 2005 provato),
        // Wayback da solo giallo, anno sbagliato rosso mai rietichettato.
        // Ere: prima del 1/11/2021 Lazzi/CTT Nord-Vaibus (contesto CLAP/
        // C.LU.B./VAIBUS da documentare caso per caso), dal 2021 Autolinee
        // Toscane stagioni reali. Anti-crash invariato: 1600 tile max.
        ImGui::SeparatorText("Macchina del tempo Versilia");
        ImGui::TextWrapped("Citta Versilia: Viareggio, Torre del Lago, Camaiore, Pietrasanta, Forte dei Marmi, Seravezza, Stazzema, Massarosa. Scrivi citta+anno sopra e premi Crea: verde solo orari con periodo stampato che copre l'anno (Viareggio Lazzi 2005 provato), giallo cerca Wayback/PDF datati, rosso mai rietichettare anni vicini.");
        ImGui::TextWrapped("Mappa: strade/case/fermate OSM di oggi etichettate come oggi; snapshot strade datato solo se fonte datata provata, altrimenti niente finzione storica. Generazione a fasi da 100 tile, blocco anti-crash sopra 1600 tile: Versilia intera in una mappa sola no, una citta/linea alla volta.");
        if (ImGui::SmallButton("Wayback Lazzi (Versilia)")) open_url(cdx_url("lazzi.it", s.year, s.city));
        ImGui::SameLine();
        if (ImGui::SmallButton("Wayback CTT Nord")) open_url(cdx_url("cttnord.it", s.year, s.city));
        ImGui::SameLine();
        if (ImGui::Button("Esporta piano Versilia anno+citta (JSON)", ImVec2(-1.f, 30.f))) {
            std::ofstream plan(std::filesystem::current_path() / "feditor_versilia_macchina_del_tempo.json", std::ios::binary);
            if (plan) {
                plan << "{\n  \"city\":\"" << s.city << "\",\"year\":" << s.year << ",\n"
                     << "  \"verdict_rule\":\"green only printed period covering year; Wayback alone yellow; wrong year red, never relabelled\",\n"
                     << "  \"proven\":\"Viareggio Lazzi 2005 two lines only\",\n"
                     << "  \"geometry\":\"OSM today labelled today unless dated snapshot proven\",\n"
                     << "  \"operators_era\":\"pre-2021-11-01 Lazzi/CTT Nord-Vaibus to document; from 2021 Autolinee Toscane real seasons\",\n"
                     << "  \"tile_guard\":{\"safe\":400,\"warn\":900,\"block\":1600,\"phase\":100}\n}\n";
                s.status = "Piano Versilia esportato: feditor_versilia_macchina_del_tempo.json";
            } else s.status = "Export piano Versilia fallito: cartella non scrivibile.";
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
        ImGui::SameLine();
        if (ImGui::SmallButton("Catalogo nazionale dati.gov.it GTFS"))
            open_url("https://www.dati.gov.it/node/192?tags=gtfs");
        ImGui::TextWrapped("dati.gov.it e' il catalogo nazionale per scoprire dataset GTFS ufficiali (es. Lecce, Milano AMAT, Trenord Lombardia). Controllo 2026-12-29: nessun dataset Autoguidovie/AGI li' dentro, quindi non e' la fonte AGI: per AGI restano sito ufficiale, palina/Real Time e Agenzia TPL.");
        if (ImGui::Button("Copia comando GTFS per questa città/anno", ImVec2(-1.f, 30.f))) {
            const std::string cmd = "python tools/gtfs_sources.py list --city " + std::string(s.city) +
                "\npython tools/gtfs_sources.py get at-toscana --year " + std::to_string(s.year) + "\n";
            ImGui::SetClipboardText(cmd.c_str());
            s.status = "Comando GTFS copiato: incollalo nel terminale, nella cartella Feditor.";
        }
        ImGui::SeparatorText("Operatori per regione");
        ImGui::TextWrapped("Prima scegli la regione, poi carica gli operatori di quella regione. Lombardia: PDF orari completi per linea e PDF singola palina/fermata dove esiste davvero (AGI palina, Trenord stazione). Solo pagine ufficiali verificate: nessun endpoint inventato, PDF attuali non sono prova storica. Registro completo: tools/operator_registry.py");
        const char* regions[] = {"Lombardia", "Toscana", "Veneto", "Altre regioni (catalogo)"};
        ImGui::Combo("Regione", &s.region, regions, 4);
        ImGui::InputText("Cerca linea (es. z509)", s.line_search, sizeof(s.line_search));
        if (lower(s.line_search) == "z509") {
            ImGui::TextColored(ImVec4(0.35f, 0.9f, 0.45f, 1.f),
                "z509 = STAR Mobility: Motta Visconti - Milano Famagosta M2 (PDF ufficiali STAR, dal 14/09/2026).");
            ImGui::TextWrapped("Fermate principali: Trivolzio-Paese, Bereguardo, Motta Visconti, Casorate Primo, Vernate, Noviglio Santa Corinna, Binasco Autostazione, Milano Famagosta M2.");
            ImGui::TextWrapped("Dataset estratto dai PDF di Ovi: tools/z509_star_dataset.json (andata 38 corse, ritorno 36, Lun-Ven e Sab). PDF originali non ripubblicati. AllTransUA route 14450: fonte candidata da verificare, non usata come prova.");
            if (ImGui::SmallButton("Apri orari STAR Mobility (z509)"))
                open_url("https://starmobility.it/orari-autobus/");
            ImGui::SameLine();
            if (ImGui::SmallButton("AllTransUA 14450 (da verificare)"))
                open_url("https://www.alltransua.com/database/route/14450");
        }
        struct RegOp { const char* name; const char* area; const char* site; const char* gtfs; const char* pdf_complete; const char* pdf_stop; };
        static const RegOp lombardia[] = {
            {"STAR Mobility (z509)", "Milano sud-ovest/Lodi/Pavia", "https://starmobility.it/orari-autobus/", "https://agenziatpl.it/open-data/gtfs", "https://starmobility.it/orari-autobus/", ""},
            {"Autoguidovie AGI Milano Sud-Est (Z)", "Milano sud-est", "https://milanosudest.autoguidovie.it/it/orario-milano-sudest-scolastico2425", "https://agenziatpl.it/open-data/gtfs", "https://milanosudest.autoguidovie.it/it/orario-milano-sudest-scolastico2425", "https://tools.autoguidovie.it/agiwebtools/realtimeMobile.aspx?lotto=SE"},
            {"Autoguidovie AGI Pavia (110)", "Pavia", "https://sim.110.prod.instant-system.com/it", "https://agenziatpl.it/open-data/gtfs", "https://sim.110.prod.instant-system.com/it", ""},
            {"AddaBus", "Lodi/Adda", "https://addabus.it/", "", "https://addabus.it/", ""},
            {"ATM Milano", "Milano urbano", "", "https://agenziatpl.it/open-data/gtfs", "", ""},
            {"Trenord (sito ufficiale + GTFS)", "Ferrovie Lombardia", "https://www.trenord.it/", "https://www.dati.lombardia.it/download/3z4k-mxz9/application%2Fzip", "https://www.trenord.it/en/routes-and-timetables/", "https://www.trenord.it/en/routes-and-timetables/"},
            {"NET Nord Est Trasporti", "Milano nord-est/Monza", "https://www.nordesttrasporti.it/", "https://agenziatpl.it/open-data/gtfs", "https://www.nordesttrasporti.it/", ""},
            {"Air Pullman (CAL)", "Milano nord-ovest", "", "https://agenziatpl.it/open-data/gtfs", "", ""},
            {"Movibus (Z6xx)", "Milano ovest", "https://movibus.it/orari-autobus/", "https://agenziatpl.it/open-data/gtfs", "https://movibus.it/orari-autobus/", ""},
            {"STAV Autolinee (z55x)", "Milano sud-ovest/Vigevano", "https://stavautolinee.it/orari-corse/", "https://agenziatpl.it/open-data/gtfs", "https://stavautolinee.it/orari-corse/", ""},
            {"STIE", "Milano ovest", "", "https://agenziatpl.it/open-data/gtfs", "", ""},
            {"FORTI Autoservizi", "Lodi", "", "https://agenziatpl.it/open-data/gtfs", "", ""},
            {"ASF Autolinee (C110/C140)", "Como/Lecco", "https://www.asfautolinee.it/", "", "https://www.asfautolinee.it/", ""},
            {"Arriva Bergamo (ex SAL/SAB)", "Bergamo/Lecco", "https://bergamo.arriva.it/orari-e-percorsi/", "https://mobilitydatabase.org/feeds/gtfs/mdb-3746", "https://bergamo.arriva.it/orari-e-percorsi/", ""},
            {"Arriva Brescia", "Brescia", "https://brescia.arriva.it/orari-e-percorsi/", "https://mobilitydatabase.org/feeds/gtfs/mdb-3746", "https://brescia.arriva.it/orari-e-percorsi/", ""},
            {"Arriva Cremona", "Cremona", "https://cremona.arriva.it/orari-e-percorsi/", "https://mobilitydatabase.org/feeds/gtfs/mdb-3746", "https://cremona.arriva.it/orari-e-percorsi/", ""},
            {"Bergamo Trasporti / ATB", "Bergamo urbano", "https://www.atb.bergamo.it/", "", "https://www.atb.bergamo.it/trasporti-pubblici/linee", ""},
            {"Brescia Trasporti / Brescia Mobilita", "Brescia urbano/metro", "https://www.bresciamobilita.it/", "", "https://www.bresciamobilita.it/", ""},
            {"APAM Mantova", "Mantova", "https://www.apam.it/it/orari-completi-linee", "", "https://www.apam.it/it/orari-completi-linee", ""},
            {"Linee Lecco / Lecco Trasporti", "Lecco", "https://www.leccotrasporti.it/", "", "https://www.leccotrasporti.it/", ""},
            {"SAL Autoservizi (ora Arriva)", "Bergamo-Lecco", "https://www.sal-autoservizi.it/", "", "https://www.sal-autoservizi.it/", ""},
        };
        static const RegOp toscana[] = {
            {"Autolinee Toscane (97)", "Regionale Toscana", "https://sim.97.prod.instant-system.com/it", "https://regionetoscana.smartregion.toscana.it/mobility/artifacts/gtfs", "", ""},
        };
        static const RegOp veneto[] = {
            {"Dolomiti Bus (orari ufficiali)", "Belluno/Cortina/Feltre/Cadore", "https://dolomitibus.it/it/l/orario-dolomiti/index", "", "https://dolomitibus.it/it/l/orario-dolomiti/index", ""},
        };
        const RegOp* reg_ops = s.region == 0 ? lombardia : (s.region == 1 ? toscana : veneto);
        const int reg_count = s.region == 0 ? static_cast<int>(sizeof(lombardia) / sizeof(lombardia[0]))
                              : s.region == 1 ? static_cast<int>(sizeof(toscana) / sizeof(toscana[0]))
                                              : static_cast<int>(sizeof(veneto) / sizeof(veneto[0]));
        if (s.region == 3) {
            ImGui::TextWrapped("Registro altre regioni da popolare con fonti verificate: per ora usa il catalogo nazionale dati.gov.it GTFS e Mobility Database, nessun operatore inventato.");
            if (ImGui::SmallButton("Catalogo nazionale dati.gov.it GTFS##regioni"))
                open_url("https://www.dati.gov.it/node/192?tags=gtfs");
            ImGui::SameLine();
            if (ImGui::SmallButton("Catalogo Mobility Database##regioni"))
                open_url("https://mobilitydatabase.org/");
        } else {
            ImGui::Text("%s: %d operatori caricati (scorri la lista per vederli tutti)", regions[s.region], reg_count);
            ImGui::BeginChild("operatori_regione", ImVec2(0.f, 320.f), true, ImGuiWindowFlags_AlwaysVerticalScrollbar);
            for (int i = 0; i < reg_count; ++i) {
                ImGui::PushID(i);
                ImGui::BulletText("%d/%d %s - %s", i + 1, reg_count, reg_ops[i].name, reg_ops[i].area);
                if (reg_ops[i].site[0]) {
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Sito ufficiale")) open_url(reg_ops[i].site);
                }
                if (reg_ops[i].gtfs[0]) {
                    ImGui::SameLine();
                    if (ImGui::SmallButton("GTFS/Catalogo - leggi dentro Feditor")) start_pdf_inapp(reg_ops[i].gtfs);
                }
                if (reg_ops[i].pdf_complete[0]) {
                    ImGui::SameLine();
                    if (ImGui::SmallButton("PDF orari completi - leggi dentro Feditor")) start_pdf_inapp(reg_ops[i].pdf_complete);
                }
                if (reg_ops[i].pdf_stop[0]) {
                    ImGui::SameLine();
                    if (ImGui::SmallButton("PDF palina/fermata - leggi dentro Feditor")) start_pdf_inapp(reg_ops[i].pdf_stop);
                }
                ImGui::PopID();
            }
            ImGui::EndChild();
            ImGui::TextWrapped("GTFS Arriva: catalogo Mobility Database mdb-3746, feed BusOne Community rielaborato, non ufficiale operatore. Siti Arriva Bergamo/Brescia/Cremona sono ufficiali. Nessuna API Origami/Aesys usata.");
            if (s.region == 0)
                ImGui::TextWrapped("GTFS/Catalogo Agenzia TPL (CC BY 4.0): alcuni feed non ancora disponibili (AGI, STIE, FORTI, STAR Lodi) - lo dice la pagina ufficiale, non si inventa il link diretto.");
            if (s.region == 2)
                ImGui::TextWrapped("Dolomiti Bus: orari ufficiali dolomitibus.it. Piattaforma Origami/Aesys (dolomitibus.origami.aesys.com) = microservizio API per dispositivi Dolomitibus, non download GTFS pubblico documentato: non usato come GTFS. Feed community BusOne escluso, GTFS ufficiale diretto non verificato.");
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
        ImGui::SameLine();
        if (ImGui::SmallButton("Trenord orari (sito ufficiale)"))
            open_url("https://www.trenord.it/");
        ImGui::SameLine();
        if (ImGui::SmallButton("Dolomiti Bus orari (sito ufficiale)"))
            open_url("https://dolomitibus.it/it/l/orario-dolomiti/index");
        ImGui::TextWrapped("Nota: 110 è la rete AGI di Pavia. Nessun numero Instant System verificato per AGI Milano/linee Z, STAR Mobility, AddaBus o Trenord: non inventarlo, per loro si apre il sito ufficiale. Trenord usa Mia-Platform (MIA), non Instant System: linee S/R/RE dal sito ufficiale e GTFS dati.lombardia.it nella lista operatori Lombardia, nessun endpoint MIA inventato.");
        ImGui::SeparatorText("Autoguidovie: PDF orari singola palina");
        ImGui::TextWrapped("Scrivi il codice palina: 3 lettere + 3 numeri (esempi PLT081, PLT082) e Feditor importa il PDF ufficiale Autoguidovie con gli orari attuali di quella fermata, dentro l app (download in cache, testo estratto, sidecar). Orari attuali della palina: NON è una prova storica per un anno passato. Niente browser.");
        ImGui::InputText("Codice palina Autoguidovie", s.palina, sizeof(s.palina));
        if (ImGui::Button("Importa PDF orari palina Autoguidovie in Feditor", ImVec2(-1.f, 30.f))) {
            std::string url;
            if (autoguidovie_palina_url(s.palina, url)) start_pdf_inapp(url);
            else s.status = "Codice palina non valido: servono 3 lettere + 3 numeri, esempi PLT081 o PLT082.";
        }
        draw_pdf_inapp_preview();
        // Lotti AGI Real Time (segnalati da Ovi, codici MAIUSCOLI):
        // SE Sud Est, MB Monza Brianza, PD Paderno Dugnano, CR Cremona,
        // PV Pavia. Allowlist fissa: nessun testo libero nell'URL e nessuna
        // sessione ASP.NET privata nel link (il sito ne crea una nuova).
        static const char* agi_lotti_labels[] = {
            "SE - Sud Est", "MB - Monza Brianza", "PD - Paderno Dugnano",
            "CR - Cremona", "PV - Pavia"};
        static const char* agi_lotti_codes[] = {"SE", "MB", "PD", "CR", "PV"};
        ImGui::Combo("Lotto AGI Real Time", &s.agi_lotto, agi_lotti_labels,
                     IM_ARRAYSIZE(agi_lotti_labels));
        const char* lotto = agi_lotti_codes[s.agi_lotto];
        if (ImGui::Button("Recupera codice palina (Real Time desktop)", ImVec2(-1.f, 30.f)))
            open_url(std::string("https://tools.autoguidovie.it/agiwebtools/realtimeDesktop.aspx?lotto=") + lotto);
        if (ImGui::Button("Recupera codice palina (Real Time mobile)", ImVec2(-1.f, 30.f)))
            open_url(std::string("https://tools.autoguidovie.it/agiwebtools/realtimeMobile.aspx?lotto=") + lotto);
        ImGui::TextWrapped("Non conosci il codice? Scegli il lotto (SE Sud Est, MB Monza Brianza, PD Paderno Dugnano, CR Cremona, PV Pavia; lettere maiuscole), apri Real Time desktop o mobile (nessuna sessione privata nel link: il sito ne crea una nuova), scegli NON CONOSCO IL CODICE FERMATA, cerca localita/fermata oppure FERMATE VICINO ALLA MIA POSIZIONE, apri la fermata e leggi il codice 3 lettere + 3 numeri da scrivere qui sopra.");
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
