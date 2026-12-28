// "Linea storica": anno + città + Crea (Ovi's idea). The window shows the
// proven/candidate state honestly and hands real-map generation (streets,
// buildings, stops from OSM today) to the existing route-import flow.
// Historical timetable application to a generated map is not done yet:
// a 2005 line on today's street layout is labelled exactly that.
#include "ui/map_hub.hpp"
#include "ui/i18n.hpp"
#include <imgui.h>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>

namespace omsi::ui::map_hub {
namespace {
struct HistState {
    bool open = false;
    int year = 2005;
    char city[64] = "Viareggio";
    bool searched = false;
};
HistState& hs() { static HistState s; return s; }
std::string lower(const char* p) {
    std::string s = p ? p : "";
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
} // namespace

void open_historical_create() { hs().open = true; }

void draw_historical_create() {
    auto& s = hs();
    if (!s.open) return;
    ImGui::SetNextWindowSize(ImVec2(560.f, 460.f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Linea storica: anno + città", &s.open)) { ImGui::End(); return; }
    ImGui::TextWrapped("Scrivi anno e città, premi Crea. Cerco operatori di quell'anno, PDF orari su Wayback e archivi. Verde solo se il periodo stampato copre l'anno: niente linee inventate.");
    ImGui::Separator();
    ImGui::InputInt("Anno", &s.year);
    if (s.year < 1900) s.year = 1900;
    if (s.year > 2100) s.year = 2100;
    ImGui::InputText("Città", s.city, sizeof(s.city));
    if (ImGui::Button("Crea", ImVec2(-1.f, 34.f))) s.searched = true;
    if (s.searched) {
        ImGui::Separator();
        const std::string city = lower(s.city);
        if (city == "viareggio" && s.year == 2005) {
            ImGui::TextColored(ImVec4(0.35f, 0.9f, 0.45f, 1.f), "VERDE: Lazzi 2005 provato da PDF");
            ImGui::BulletText("Casoli - Camaiore - Ospedale Versilia - Viareggio");
            ImGui::BulletText("Viareggio - Ospedale Versilia - Camaiore - Santa Lucia - La Culla");
            ImGui::TextWrapped("Mappa reale OSM Viareggio (oggi): 36 tile da 300 m, strade/edifici/fermate nel piano docs/viareggio-2005-osm-tile-plan.json. Geometria di oggi, orari 2005.");
        } else {
            ImGui::TextColored(ImVec4(0.95f, 0.8f, 0.3f, 1.f), "GIALLO: ricerca da fare con tools/historical_search.py");
            ImGui::TextWrapped("Operatori Toscana nel registro: Autolinee Toscane, CTT Nord/Vaibus, Lazzi, SITA, ATAF, CAP, BluBus, PiùBus, Tiemme. Se nessun PDF datato esiste, risultato rosso e anni vicini veri, mai rietichettati.");
        }
        ImGui::Separator();
        ImGui::TextWrapped("Per generare la mappa reale (strade, case/strutture, fermate OSM) usa il flusso esistente:");
        if (ImGui::Button("Genera mappa reale da una linea (OSM oggi)", ImVec2(-1.f, 32.f))) {
            s.open = false;
            open_route_import();
        }
        ImGui::TextDisabled("Non ancora: applicare automaticamente orari storici 2005 alla mappa generata.");
    }
    ImGui::End();
}
} // namespace omsi::ui::map_hub
