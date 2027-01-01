#include "routegen/osm_data.hpp"
#include "omsi/pdf_timetable.hpp"
#include "omsi/safe_crt.hpp"
#include "routegen/old_lines.hpp"
#include "routegen/own_line.hpp"
#include "routegen/place_data.hpp"
#include "routegen/local_region.hpp"
#include "routegen/netex_import.hpp"

#include "../../third_party/miniz/miniz.h"
#include "omsi/http_client.hpp"
#include "omsi/logger.hpp"
#include "omsi/path_utf8.hpp"
#include "ui/i18n.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <climits>
#include <condition_variable>
#include <deque>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <functional>
#include <locale>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <bit>
#include <sstream>
#include <string_view>
#include <unordered_map>
#include "routegen/gtfs_times.hpp"
#include "routegen/line_index.hpp"
#include <thread>
#include <tuple>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace omsi::routegen {

namespace fs = std::filesystem;
using omsi::ui::i18n::tr_lit;

const std::string& tag(const Tags& t, const char* k) {
    static const std::string none;
    for (const auto& [a, b] : t)
        if (a == k) return b;
    return none;
}

namespace {

// A point of a drawn way. Milan's file (ATM, 2026) has them in the Gulf of Guinea: its degrees were taken for metres of the
// Italian grid (Monte Mario, zone 1) and turned into degrees once more. That is undone: the grid's own way there.
std::pair<double, double> shape_point(const std::string& la, const std::string& lo) {
    double lat = std::strtod(la.c_str(), nullptr), lon = std::strtod(lo.c_str(), nullptr);
    if (!std::isfinite(lat) || lat < -90 || lat > 90) lat = 0;
    if (!std::isfinite(lon) || lon < -180 || lon > 180) lon = 0;
    if (std::fabs(lat) > 0.001 || lat == 0 || lon < -4.3568 || lon > -4.3553) return {lat, lon};
    constexpr double kRad = 3.14159265358979323846 / 180, a = 6378388, f = 1.0 / 297, n = f / (2 - f), k = 0.9996;
    const double A = a / (1 + n) * (1 + n * n / 4 + n * n * n * n / 64), s = 2 * std::sqrt(n) / (1 + n), p = std::sin(lat * kRad), l = (lon - 9) * kRad;
    const double al[3] = {n / 2 - 2 * n * n / 3 + 5 * n * n * n / 16, 13 * n * n / 48 - 3 * n * n * n / 5, 61 * n * n * n / 240};
    const double t = std::sinh(std::atanh(p) - s * std::atanh(s * p)), x = std::atan2(t, std::cos(l)), e = std::atanh(std::sin(l) / std::sqrt(1 + t * t));
    double y = x, z = e;
    for (int j = 0; j < 3; ++j) {
        const double m = 2.0 * (j + 1);
        y += al[j] * std::sin(m * x) * std::cosh(m * e), z += al[j] * std::cos(m * x) * std::sinh(m * e);
    }
    return {k * A * y, 1500000 + k * A * z};
}


// ---- a small JSON reader: walks the "elements" array and fills OsmData as it goes (no tree in memory) ----
struct Reader {
    const char* p;
    const char* e;
    bool bad = false;
    void ws() {
        while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) ++p;
    }
    bool eat(char c) {
        ws();
        if (p < e && *p == c) {
            ++p;
            return true;
        }
        return false;
    }
    std::string str() {
        std::string o;
        ws();
        if (p >= e || *p != '"') {
            bad = true;
            return o;
        }
        ++p;
        while (p < e && *p != '"') {
            if (*p == '\\' && p + 1 < e) {
                ++p;
                switch (*p) {
                case 'n': o += '\n'; break;
                case 't': o += '\t'; break;
                case 'r': o += '\r'; break;
                case 'b': case 'f': break;
                case 'u': {
                    if (e - p < 5) {
                        bad = true;
                        return o;
                    }
                    unsigned c = static_cast<unsigned>(std::strtoul(std::string(p + 1, 4).c_str(), nullptr, 16));
                    p += 4;
                    if (c >= 0xD800 && c < 0xDC00 && e - p > 6 && p[1] == '\\' && p[2] == 'u') {
                        const unsigned lo = static_cast<unsigned>(std::strtoul(std::string(p + 3, 4).c_str(), nullptr, 16));
                        c = 0x10000 + ((c - 0xD800) << 10) + (lo - 0xDC00);
                        p += 6;
                    }
                    if (c < 0x80) o += static_cast<char>(c);
                    else if (c < 0x800) o += static_cast<char>(0xC0 | (c >> 6)), o += static_cast<char>(0x80 | (c & 63));
                    else if (c < 0x10000)
                        o += static_cast<char>(0xE0 | (c >> 12)), o += static_cast<char>(0x80 | ((c >> 6) & 63)),
                            o += static_cast<char>(0x80 | (c & 63));
                    else
                        o += static_cast<char>(0xF0 | (c >> 18)), o += static_cast<char>(0x80 | ((c >> 12) & 63)),
                            o += static_cast<char>(0x80 | ((c >> 6) & 63)), o += static_cast<char>(0x80 | (c & 63));
                    break;
                }
                default: o += *p;
                }
                ++p;
            } else {
                o += *p++;
            }
        }
        if (p < e) ++p;
        else bad = true;
        return o;
    }
    double num() {
        ws();
        char* q = nullptr;
        const double v = std::strtod(p, &q);
        if (q == p) bad = true;
        else p = q;
        return v;
    }
    std::int64_t inum() {
        ws();
        char* q = nullptr;
        const long long v = std::strtoll(p, &q, 10);
        if (q == p) bad = true;
        else p = q;
        return v;
    }
    void skip() {
        ws();
        if (p >= e) {
            bad = true;
            return;
        }
        if (*p == '"') {
            (void)str();
        } else if (*p == '{' || *p == '[') {
            const char close = *p == '{' ? '}' : ']';
            const bool obj = *p == '{';
            ++p;
            if (eat(close)) return;
            while (!bad) {
                if (obj) {
                    (void)str();
                    if (!eat(':')) bad = true;
                }
                skip();
                if (eat(',')) continue;
                if (!eat(close)) bad = true;
                break;
            }
        } else {
            while (p < e && *p != ',' && *p != '}' && *p != ']') ++p;
        }
    }
    template <class F> void object(F&& f) {
        if (!eat('{')) {
            bad = true;
            return;
        }
        if (eat('}')) return;
        while (!bad) {
            const std::string k = str();
            if (!eat(':')) {
                bad = true;
                return;
            }
            f(k);
            if (eat(',')) continue;
            if (!eat('}')) bad = true;
            return;
        }
    }
    template <class F> void array(F&& f) {
        if (!eat('[')) {
            bad = true;
            return;
        }
        if (eat(']')) return;
        while (!bad) {
            f();
            if (eat(',')) continue;
            if (!eat(']')) bad = true;
            return;
        }
    }
};

std::wstring widen(const std::string& s) { return std::wstring(s.begin(), s.end()); } // (ASCII only: URLs)

std::string url_escape(const std::string& s) {
    std::string o;
    for (unsigned char c : s) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += static_cast<char>(c);
        else {
            char b[4];
            std::snprintf(b, sizeof(b), "%%%02X", c);
            o += b;
        }
    }
    return o;
}

constexpr const wchar_t* kUa = L"User-Agent: Feditor-Renew/1.44 (+https://github.com/Technicolor789/Feditor-OMSI-2_Renew)\r\n";

bool pause(int ms, const Job* job) {
    for (int t = 0; t < ms; t += 100) {
        if (job && job->cancelled()) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return !(job && job->cancelled());
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

} // namespace

bool parse_osm_json(const std::string& text, OsmData& d) {
    Reader r{text.data(), text.data() + text.size()};
    bool any = false;
    r.object([&](const std::string& key) {
        if (key != "elements") return r.skip();
        any = true;
        r.array([&] {
            std::string type;
            std::int64_t id = 0;
            ONode n;
            OWay w;
            ORelation rel;
            Tags tags;
            r.object([&](const std::string& k) {
                if (k == "type") type = r.str();
                else if (k == "id") id = r.inum();
                else if (k == "lat") n.lat = r.num();
                else if (k == "lon") n.lon = r.num();
                else if (k == "nodes") r.array([&] { w.nodes.push_back(r.inum()); });
                else if (k == "tags") r.object([&](const std::string& tk) { tags.emplace_back(tk, r.str()); });
                else if (k == "members")
                    r.array([&] {
                        OMember m;
                        r.object([&](const std::string& mk) {
                            if (mk == "type") {
                                const auto t = r.str();
                                m.type = t.empty() ? 'w' : t[0];
                            } else if (mk == "ref") m.ref = r.inum();
                            else if (mk == "role") m.role = r.str();
                            else r.skip();
                        });
                        rel.members.push_back(std::move(m));
                    });
                else r.skip();
            });
            if (r.bad) return;
            if (type == "node") {
                auto& o = d.nodes[id];
                o.lat = n.lat;
                o.lon = n.lon;
                if (!tags.empty()) o.tags = std::move(tags); // (the skeleton copy of a node has none)
            } else if (type == "way") {
                auto& o = d.ways[id];
                o.id = id;
                if (!w.nodes.empty()) o.nodes = std::move(w.nodes);
                if (!tags.empty()) o.tags = std::move(tags);
            } else if (type == "relation") {
                auto& o = d.rels[id];
                o.id = id;
                if (!rel.members.empty()) o.members = std::move(rel.members);
                if (!tags.empty()) o.tags = std::move(tags);
            }
        });
    });
    return any && !r.bad;
}

namespace {
std::mutex g_answers_mu;
std::filesystem::path g_answers;

// A small answer kept on disk. days: older ones do not count.
std::filesystem::path answer_file(const std::string& what) {
    std::lock_guard<std::mutex> lk(g_answers_mu);
    if (g_answers.empty()) return {};
    std::uint64_t h = 1469598103934665603ull;
    for (const char c : what) h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ull;
    char n[32];
    std::snprintf(n, sizeof(n), "%016llx.json", static_cast<unsigned long long>(h));
    return g_answers / n;
}
// What a server said instead of an answer, in a few words.
std::string why_not(const std::string& t) {
    const auto k = t.find("runtime error");
    std::string s = k == std::string::npos ? "(" + std::to_string(t.size()) + " bytes) " + t.substr(0, 80) : t.substr(k, 120);
    for (auto& c : s)
        if (static_cast<unsigned char>(c) < 32) c = ' ';
    return s;
}
std::string kept_answer(const std::string& what, int days) {
    const auto p = answer_file(what);
    std::error_code ec;
    const auto t = std::filesystem::last_write_time(p, ec);
    if (p.empty() || ec || std::filesystem::file_time_type::clock::now() - t > std::chrono::hours(24 * days)) return {};
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}
void keep_answer(const std::string& what, const std::string& t) {
    const auto p = answer_file(what);
    if (p.empty()) return;
    std::error_code ec;
    std::filesystem::create_directories(p.parent_path(), ec);
    auto part = p;
    part += ".part";
    {
        std::ofstream out(part, std::ios::binary);
        out.write(t.data(), static_cast<std::streamsize>(t.size()));
        if (!out) return;
    }
    std::filesystem::rename(part, p, ec);
}
} // namespace

void keep_answers_in(const std::filesystem::path& dir) {
    std::lock_guard<std::mutex> lk(g_answers_mu);
    g_answers = dir;
}

namespace {
// Public Overpass instances listed on the OSM wiki (Overpass API + List of OSM-based
// services, checked 2026-12-30), no key, fair use (docs/provider-osm-fallback.md).
// Dedupe: overpass.kumi.systems is the old name of overpass.private.coffee and
// h24.atownsend.org.uk is the old name of overpass.atownsend.org.uk: listing an alias
// would ask the same provider twice, so only current names stay. VK Maps is listed by
// the wiki as temporarily suspended, so it stays registered but disabled until the
// wiki unsuspends it. Regional instances are asked only when every bbox in the query
// lies inside their coverage; a query without a bbox goes to global instances only.
struct OverpassProvider {
    const char* name;
    const char* url;
    bool enabled;
    bool global;
    double south, west, north, east; // (regional coverage, ignored when global)
};
constexpr int kServers = 6;
constexpr OverpassProvider kProviders[kServers] = {
    {"Overpass principale", "https://overpass-api.de/api/interpreter", true, true, -90, -180, 90, 180},
    {"Private.coffee", "https://overpass.private.coffee/api/interpreter", true, true, -90, -180, 90, 180},
    {"Britain and Ireland (atownsend)", "https://overpass.atownsend.org.uk/api/interpreter", true, false, 49.0, -11.0, 61.0, 2.0},
    {"MapRVA Virginia", "https://overpass.maprva.org/api/interpreter", true, false, 36.5, -83.7, 39.5, -75.2},
    {"Ethiopia OpenPlaceGuide", "https://ethiopia.overpass.openplaceguide.org/api/interpreter", true, false, 3.0, 33.0, 15.0, 43.0},
    {"VK Maps (sospeso)", "https://maps.mail.ru/osm/tools/overpass/api/interpreter", false, true, -90, -180, 90, 180},
};
constexpr const char* kHosts[kServers] = {kProviders[0].url, kProviders[1].url, kProviders[2].url,
                                          kProviders[3].url, kProviders[4].url, kProviders[5].url};
// Which providers may answer this query: enabled globals always; a regional one only
// if the query carries bboxes and every bbox fits its coverage (never guess coverage).
std::vector<bool> eligible_providers(const std::string& query) {
    std::vector<std::array<double, 4>> boxes;
    for (std::size_t i = 0; i < query.size(); ++i) {
        if (query[i] != '(' && query.compare(i, 6, "[bbox:") != 0) continue;
        const char* begin = query.c_str() + i + (query[i] == '(' ? 1 : 6);
        char* end = nullptr;
        std::array<double, 4> b{};
        bool ok = true;
        for (int k = 0; k < 4; ++k) {
            b[k] = std::strtod(begin, &end);
            if (end == begin) { ok = false; break; }
            begin = end;
            while (*begin == ' ') ++begin;
            if (k < 3) {
                if (*begin != ',') { ok = false; break; }
                ++begin;
            }
        }
        if (ok && b[0] >= -90 && b[2] <= 90 && b[1] >= -180 && b[3] <= 180 && b[0] < b[2] && b[1] < b[3]) boxes.push_back(b);
    }
    std::vector<bool> yes(kServers, false);
    for (int i = 0; i < kServers; ++i) {
        if (!kProviders[i].enabled) continue;
        if (kProviders[i].global) { yes[i] = true; continue; }
        if (boxes.empty()) continue;
        yes[i] = true;
        for (const auto& b : boxes)
            if (b[0] < kProviders[i].south || b[1] < kProviders[i].west || b[2] > kProviders[i].north || b[3] > kProviders[i].east) yes[i] = false;
    }
    return yes;
}
std::mutex g_servers_mu;
// Until when each server asked to be left alone (time_t): nobody asks it anything before, whatever window or thread it is.
// Also on disk, beside the answers: it holds after Feditor is closed, and for another one running.
long long g_until[kServers]{};
constexpr long long kLongest = 24 * 3600;

std::filesystem::path rest_file() {
    std::lock_guard<std::mutex> lk(g_answers_mu);
    return g_answers.empty() ? std::filesystem::path{} : g_answers / "descanso.txt";
}
void read_rests() { // (g_servers_mu held)
    const auto p = rest_file();
    if (p.empty()) return;
    std::ifstream in(p);
    in.imbue(std::locale::classic());
    const long long now = std::time(nullptr);
    std::string host;
    for (long long until = 0; in >> host >> until;)
        for (int i = 0; i < kServers; ++i)
            if (host == kHosts[i] && until > g_until[i] && until <= now + kLongest + 120) g_until[i] = until; // (further: the clock was changed)
}
void write_rests() { // (g_servers_mu held)
    const auto p = rest_file();
    if (p.empty()) return;
    std::error_code ec;
    std::filesystem::create_directories(p.parent_path(), ec);
    auto part = p;
    part += "." + std::to_string(GetCurrentProcessId()) + ".part";
    {
        std::ofstream out(part);
        out.imbue(std::locale::classic());
        const long long now = std::time(nullptr);
        for (int i = 0; i < kServers; ++i)
            if (g_until[i] > now) out << kHosts[i] << ' ' << g_until[i] << '\n';
        if (!out) return;
    }
    std::filesystem::rename(part, p, ec);
    if (ec) std::filesystem::remove(part, ec);
}
// How long a refusal asks for: its Retry-After, or "blocked for 34 minutes" in its text. 0: it does not say.
long long rest_asked(int retry_after, const std::string& t) {
    long long s = retry_after;
    if (const auto k = t.find("blocked for "); k != std::string::npos) {
        char* unit = nullptr;
        const long long n = std::strtoll(t.c_str() + k + 12, &unit, 10);
        while (*unit == ' ') ++unit;
        const long long each = !std::strncmp(unit, "minute", 6) ? 60 : !std::strncmp(unit, "hour", 4) ? 3600 : !std::strncmp(unit, "day", 3) ? 86400 : !std::strncmp(unit, "second", 6) ? 1 : 0;
        if (n > 0 && n <= 100000) s = (std::max)(s, (n + (each > 1 ? 1 : 0)) * each); // (it says whole minutes: the one begun too)
    }
    return (std::clamp)(s, 0LL, kLongest);
}
// When the first of them may be asked again; 0: one may be asked now.
long long first_free(const std::vector<bool>* eligible = nullptr) { // (g_servers_mu held)
    read_rests();
    const long long now = std::time(nullptr);
    long long first = 0;
    for (int i = 0; i < kServers; ++i) {
        if (!kProviders[i].enabled || (eligible && !(*eligible)[i])) continue;
        if (g_until[i] <= now) return 0; // (one eligible provider may be asked now)
        if (!first || g_until[i] < first) first = g_until[i];
    }
    return first;
}
} // namespace

std::string servers_rest_for(const std::vector<bool>& eligible) {
    long long first = 0;
    {
        std::lock_guard<std::mutex> lk(g_servers_mu);
        first = first_free(&eligible);
    }
    if (!first) return {};
    const std::time_t at = static_cast<std::time_t>(first) + 59; // (shown in whole minutes: never early)
    std::tm tm{};
    localtime_s(&tm, &at);
    char hour[16], b[300];
    std::snprintf(hour, sizeof(hour), "%02d:%02d", tm.tm_hour, tm.tm_min);
    std::snprintf(b, sizeof(b), "I server OpenStreetMap hanno chiesto di aspettare fino alle %s (riposo provider rispettato)", hour);
    return b;
}
std::string servers_rest() { return servers_rest_for(std::vector<bool>(kServers, true)); }
long long servers_rest_until() {
    std::lock_guard<std::mutex> lk(g_servers_mu);
    return first_free();
}

namespace {
// At most two Overpass requests in flight in the whole program, whatever window/thread asks:
// the public mirrors answer 504/429 (or drop the connection) when hammered, and then everybody waits longer.
std::mutex g_gate_mu;
std::condition_variable g_gate_cv;
int g_gate_in = 0;
struct Gate {
    bool held = false;
    ~Gate() {
        if (!held) return;
        { std::lock_guard<std::mutex> lk(g_gate_mu); --g_gate_in; }
        g_gate_cv.notify_one();
    }
    bool take(const Job* job) {
        std::unique_lock<std::mutex> lk(g_gate_mu);
        while (g_gate_in >= 2) {
            if (job && job->cancelled()) return false;
            g_gate_cv.wait_for(lk, std::chrono::milliseconds(200));
        }
        ++g_gate_in;
        held = true;
        return true;
    }
};
// Cache replies are written whole or not at all: a half-written file used to poison later runs.
void write_cache_atomic(const fs::path& file, const std::string& t) {
    if (file.empty()) return;
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    auto part = file;
    part += "." + std::to_string(GetCurrentProcessId()) + ".part";
    { std::ofstream out(part, std::ios::binary); out.write(t.data(), static_cast<std::streamsize>(t.size())); if (!out) { fs::remove(part, ec); return; } }
    fs::rename(part, file, ec);
    if (ec) fs::remove(part, ec);
}
} // namespace

// The same question to a second server when the first is slow: the first good answer counts. Not known for a week: asked again,
// and the old one serves when nobody answers.
std::string overpass_quick(const std::string& query, std::string& err) {
    if (auto t = kept_answer(query, 7); !t.empty()) return t;
    struct Race {
        std::mutex mu;
        std::condition_variable cv;
        std::string text, err;
        int ended = 0;
    };
    const auto r = std::make_shared<Race>();
    int begun = 0;
    const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(75);
    std::unique_lock<std::mutex> lk(r->mu);
    while (r->text.empty() && std::chrono::steady_clock::now() < until) {
        if (begun < 2) {
            ++begun;
            std::thread([r, query] {
                std::string e, t = overpass(query, e, nullptr, 2);
                std::lock_guard<std::mutex> l(r->mu);
                if (r->text.empty()) r->text = std::move(t);
                if (!e.empty()) r->err = e;
                ++r->ended;
                r->cv.notify_all();
            }).detach();
        }
        if (begun < 2) r->cv.wait_for(lk, std::chrono::seconds(5), [&] { return !r->text.empty() || r->ended == begun; });
        else {
            r->cv.wait_until(lk, until, [&] { return !r->text.empty() || r->ended == begun; });
            break;
        }
    }
    if (!r->text.empty()) {
        const std::string t = r->text;
        lk.unlock();
        keep_answer(query, t);
        err.clear();
        return t;
    }
    err = r->err.empty() ? std::string("I server OpenStreetMap non rispondono") : r->err;
    lk.unlock();
    auto old = kept_answer(query, 3650);
    if (!old.empty()) err.clear();
    return old;
}

static std::atomic<std::int64_t> g_again{0};
void ask_osm_again() { g_again = fs::file_time_type::clock::now().time_since_epoch().count(); }
bool osm_stale(const fs::path& kept) {
    std::error_code ec;
    const auto t = fs::last_write_time(kept, ec);
    return !ec && (fs::file_time_type::clock::now() - t > std::chrono::hours(240) || t.time_since_epoch().count() < g_again);
}

// (for the tests: as if none of OpenStreetMap's servers answered)
static bool no_servers() {
    static const bool off = omsi::safe_crt::env_cached("FEDITOR_TEST_NO_OSM") != nullptr;
    return off;
}

std::string overpass(const std::string& query, std::string& err, const Job* job, int rounds) {
    // each server's state: queries under way, and until when the others go first after it refused one without saying for how long
    // (g_until: until when it asked not to be asked)
    std::mutex& s_mu = g_servers_mu;
    static int s_busy[kServers]{};
    static std::chrono::steady_clock::time_point s_rest[kServers]{};
    static int s_good = 0; // (the one that answered last goes first)
    using clk = std::chrono::steady_clock;
    const std::string body = "data=" + url_escape(query);
    int wait = 4000; // (grows x2 per round, capped, with jitter: mirrors recover, hammering does not help)
    if (no_servers()) return err = tr_lit("Los servidores de OpenStreetMap no responden"), std::string();
    const std::vector<bool> eligible = eligible_providers(query);
    int eligible_count = 0;
    for (bool y : eligible) eligible_count += y ? 1 : 0;
    for (int round = 0; round < rounds; ++round) {
        if (const auto rest = servers_rest_for(eligible); !rest.empty()) { // (all eligible asked for time: nobody is asked)
            err = rest;
            return {};
        }
        bool tried[kServers]{};
        for (int k = 0; k < eligible_count; ++k) {
            if (job && job->cancelled()) return {};
            int h = -1;
            for (;;) { // (a resting server is left alone for real: wait for the first rest to end, do not ask anyway)
                double wait_s = 0;
                {
                    std::lock_guard<std::mutex> lk(s_mu);
                    read_rests();
                    const long long now = std::time(nullptr);
                    double best = 1e18, earliest = 1e18;
                    for (int i = 0; i < kServers; ++i) {
                        if (!eligible[i] || tried[i] || g_until[i] > now) continue;
                        const double rest = std::chrono::duration<double>(s_rest[i] - clk::now()).count();
                        if (rest > 0) { earliest = (std::min)(earliest, rest); continue; }
                        const double cost = s_busy[i] * 4.0 + (i == s_good ? 0 : 1) + ((i - s_good + kServers) % kServers) * 0.1;
                        if (cost < best) best = cost, h = i;
                    }
                    if (h < 0 && earliest < 1e17) wait_s = earliest;
                    if (h >= 0) tried[h] = true, ++s_busy[h];
                }
                if (h >= 0 || wait_s <= 0) break;
                log::info("FEDITOR-RENEW Overpass: tutti i server liberi stanno riposando, aspetto " +
                          std::to_string(static_cast<int>(wait_s) + 1) + " s senza chiedere niente");
                if (!pause(static_cast<int>(wait_s * 1000) + 250, job)) return {};
            }
            if (h < 0) break; // (the rest asked for time)
            Gate gate;
            if (!gate.take(job)) {
                std::lock_guard<std::mutex> lk(s_mu);
                --s_busy[h];
                return {};
            }
            const auto resp = http::http_post(widen(kHosts[h]), body,
                                              std::wstring(L"Content-Type: application/x-www-form-urlencoded\r\n") + kUa);
            std::string t(resp.body.begin(), resp.body.end());
            if (resp.status == 200 && !t.empty() && t[0] == '{' && t.find("\"elements\"") != std::string::npos &&
                t.find("runtime error") == std::string::npos) {
                std::lock_guard<std::mutex> lk(s_mu);
                --s_busy[h];
                s_good = h;
                s_rest[h] = {};
                return t;
            }
            {
                std::lock_guard<std::mutex> lk(s_mu);
                --s_busy[h];
                const int rest_s = resp.status == 429 ? (std::max)(60, resp.retry_after)
                                   : resp.status == 504 || resp.status == 502 || resp.status == 503 ? 90
                                   : resp.status == 0 ? 45 : 60;
                const long long asked = rest_asked(resp.retry_after, t);
                s_rest[h] = clk::now() + std::chrono::seconds(asked > 0 ? (std::min<long long>)(rest_s, asked) : rest_s);
                if (asked > 0) {
                    read_rests();
                    g_until[h] = (std::max)(g_until[h], static_cast<long long>(std::time(nullptr)) + asked);
                    write_rests();
                    log::info(std::string("overpass ") + kHosts[h] + ": left alone for " + std::to_string(asked) + " s");
                }
            }
            err = "Provider " + std::string(kProviders[h].name) + " non ha risposto (" +
                  (resp.status ? "HTTP " + std::to_string(resp.status) : resp.error) + "); provo gli altri provider leciti e la cache";
            log::info(std::string("overpass ") + kProviders[h].name + " " + kHosts[h] + " -> " + std::to_string(resp.status) + " " + resp.error + " " + why_not(t) +
                      " | FEDITOR-RENEW: server lento/occupato, lo lascio riposare e provo un altro mirror");
        }
        if (round + 1 < rounds) {
            const int jitter = static_cast<int>(std::hash<std::string>{}(query + std::to_string(round)) % 1000);
            log::info("FEDITOR-RENEW Overpass: nessun server ha risposto, aspetto " + std::to_string((wait + jitter) / 1000) +
                      " s senza martellare i mirror, poi riprovo (giro " + std::to_string(round + 2) + "/" + std::to_string(rounds) + ")");
            if (!pause(wait + jitter, job)) return {};
        }
        wait = (std::min)(wait * 2, 60000);
    }
    if (const auto rest = servers_rest_for(eligible); !rest.empty()) err = rest;
    return {};
}

bool fetch_relation(std::int64_t id, OsmData& d, std::string& err, const Job* job) {
    for (int k = 0; k < 3 && !no_servers(); ++k) {
        if (job && job->cancelled()) return false;
        const auto resp =
            http::http_get(widen("https://api.openstreetmap.org/api/0.6/relation/" + std::to_string(id) + "/full.json"), kUa);
        if (resp.status == 200) {
            const std::string t(resp.body.begin(), resp.body.end());
            if (parse_osm_json(t, d) && d.rels.count(id)) return true;
        }
        if (resp.status == 404 || resp.status == 410) {
            err = tr_lit("Ese recorrido no existe en OpenStreetMap");
            return false;
        }
        if (!pause(1200 * (k + 1), job)) return false;
    }
    const auto t = overpass("[out:json][timeout:90];relation(" + std::to_string(id) + ");out body;>;out body qt;", err, job);
    if (!t.empty() && parse_osm_json(t, d) && d.rels.count(id)) return true;
    if (!read_region_relation(id, d, job)) return false;
    err.clear();
    return true;
}

namespace {
void merge(OsmData& to, OsmData&& from) {
    for (auto& [id, n] : from.nodes) {
        auto& o = to.nodes[id];
        o.lat = n.lat;
        o.lon = n.lon;
        if (!n.tags.empty()) o.tags = std::move(n.tags);
    }
    for (auto& [id, w] : from.ways) {
        auto& o = to.ways[id];
        o.id = id;
        if (!w.nodes.empty()) o.nodes = std::move(w.nodes);
        if (!w.tags.empty()) o.tags = std::move(w.tags);
    }
    for (auto& [id, r] : from.rels) {
        auto& o = to.rels[id];
        o.id = id;
        if (!r.members.empty()) o.members = std::move(r.members);
        if (!r.tags.empty()) o.tags = std::move(r.tags);
    }
}
} // namespace

bool fetch_features(const std::vector<Box>& boxes, OsmData& all, const fs::path& cache, std::string& all_err, Job& job,
                    const std::function<void(int, int)>& progress) {
    std::error_code ec;
    if (!cache.empty()) fs::create_directories(cache, ec);
    // a handful of boxes per query: one per tile was too many requests, all in one timed out on long lines
    constexpr std::size_t kPer = 3; // (small queries: 6 boxes timed out / 504 on the mirrors)
    const std::size_t total = (boxes.size() + kPer - 1) / kPer;
    std::mutex mu;
    int finished = 0;
    if (!cache.empty()) { // (what the servers asked for is kept there: tiles are added with no search window opened before)
        std::lock_guard<std::mutex> lk(g_answers_mu);
        if (g_answers.empty()) g_answers = cache / "busquedas";
    }
    look_up_region(cache, boxes);
    const bool spare = region_covers(cache, boxes);
    std::mutex region_mu;
    bool region_read = false, region_tried = false;
    // Geofabrik on disk FIRST (generation): if the extract is already here the
    // map must not depend on Overpass mirrors being awake. Before, generation
    // asked the providers first and only fell back per failed group, so a
    // provider outage could still stop the map with the spare on the PC.
    const auto from_region = [&](std::string& err) {
        std::lock_guard<std::mutex> lk(region_mu);
        if (region_read) return true;
        if (region_tried) return false; // (never re-read a huge .pbf per failed group)
        region_tried = true;
        OsmData d;
        if (!spare || !read_region(cache, boxes, d, err, &job)) {
            if (spare) log::warn("FEDITOR-RENEW generazione: respaldo Geofabrik presente ma non letto (" + err + "); provo cache e provider");
            return false;
        }
        region_read = true;
        note_region_used();
        job.note("Strade dal respaldo Geofabrik sul PC: nessun server OpenStreetMap chiesto.");
        log::info("FEDITOR-RENEW generazione: strade dal respaldo Geofabrik sul PC, provider non chiesti");
        std::lock_guard<std::mutex> l2(mu);
        merge(all, std::move(d));
        return true;
    };
    if (spare && !job.cancelled()) {
        std::string rerr;
        if (from_region(rerr)) {
            finished = static_cast<int>(total);
            if (progress) progress(finished, static_cast<int>(total));
            return true;
        }
    }
    auto one = [&](std::size_t g) -> bool {
        if (job.cancelled()) return false;
        std::error_code ec;
        std::string err;
        OsmData d;
        std::string body;
        std::string key;
        for (std::size_t i = g * kPer; i < (std::min)(boxes.size(), (g + 1) * kPer); ++i) {
            const auto& b = boxes[i];
            char bb[128];
            std::snprintf(bb, sizeof(bb), "(%.5f,%.5f,%.5f,%.5f)", b.s, b.w, b.n, b.e);
            key += bb;
            const std::string x = bb;
            body += "way[highway]" + x + ";way[building]" + x + ";way[natural~\"^(wood|water|tree_row|scrub|coastline|grassland|heath|beach|sand|shingle|dune|bare_rock)$\"]" + x +
                    ";way[landuse~\"^(grass|forest|recreation_ground|village_green|residential|farmland|meadow|cemetery|basin|reservoir)$\"]" + x +
                    ";way[leisure~\"^(park|garden|pitch|playground|schoolyard|common|dog_park|recreation_ground|nature_reserve|golf_course|beach_resort)$\"]" + x + ";node[leisure=beach_resort]" + x + ";node[natural=tree]" + x +
                    ";way[amenity~\"^(parking|school|grave_yard)$\"]" + x + ";way[tourism~\"^(camp_site|caravan_site)$\"]" + x + ";rel[type=multipolygon][tourism~\"^(camp_site|caravan_site)$\"]" + x + ";way[place=square]" + x +
                    ";node[amenity~\"^(bench|waste_basket|fountain)$\"]" + x + ";node[historic~\"^(monument|memorial)$\"]" + x +
                    // (the biggest left out: a river's is the whole river)
                    ";rel[type=multipolygon][natural=water]" + x + "(if:count_members()<160)" +
                    ";way[waterway~\"^(riverbank|dock|river|canal|stream|drain|ditch)$\"]" + x + ";way[man_made~\"^(pier|breakwater|groyne)$\"]" + x +
                    ";rel[type=multipolygon][natural~\"^(wood|scrub|grassland|beach|sand|shingle|bare_rock)$\"]" + x + "(if:count_members()<60)" +
                    ";rel[type=multipolygon][landuse~\"^(grass|forest)$\"]" + x + "(if:count_members()<60)" +
                    ";node[highway=crossing]" + x + ";node[crossing]" + x +
                    ";rel[type=multipolygon][leisure~\"^(park|garden|pitch|playground|common|recreation_ground)$\"]" + x +
                    ";rel[type=multipolygon][landuse~\"^(cemetery|recreation_ground|village_green)$\"]" + x +
                    ";rel[type=multipolygon][place=square]" + x + ";rel[type=multipolygon][amenity~\"^(parking|school|grave_yard)$\"]" + x +
                    ";way[railway~\"^(rail|light_rail|tram|narrow_gauge|monorail)$\"]" + x + ";way[railway~\"^(platform|platform_edge)$\"]" + x + ";node[railway=tram_stop]" + x + ";node[railway~\"^(station|halt)$\"][building]" + x + ";rel[type=multipolygon][building=train_station]" + x + ";node[crossing=traffic_signals]" + x +
                    ";node[highway~\"^(traffic_signals|bus_stop|street_lamp|stop|give_way)$\"]" + x + ";nw[traffic_calming]" + x + ";way[barrier=kerb]" + x +
                    ";way[\"area:highway\"=traffic_island]" + x +
                    ";nwr[tourism=artwork]" + x + ";nw[man_made=tower]" + x + ";nw[amenity=bus_depot]" + x + ";nw[landuse=depot]" + x + ";nw[industrial~\"depot\"]" + x + ";way[depot=bus]" + x + ";way[amenity=fountain]" + x + ";way[historic~\"^(monument|memorial)$\"]" + x + ";way[landuse=flowerbed]" + x +
                    ";node[shop]" + x + ";node[amenity~\"^(restaurant|cafe|bar|fast_food|pharmacy|bank|ice_cream)$\"]" + x + ";";
        }
        const auto named = [&](const char* version) {
            char fn[64];
            std::snprintf(fn, sizeof(fn), "osm_%016zx.json", std::hash<std::string>{}(key + version));
            return cache.empty() ? fs::path{} : cache / fn;
        };
        const fs::path file = named("v14");
        std::string t;
        const auto read_kept = [&](const fs::path& p) {
            if (p.empty() || !fs::exists(p, ec)) return;
            std::ifstream in(p, std::ios::binary);
            t.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
            if (!parse_osm_json(t, d)) t.clear(), d = {};
        };
        // (what is mapped changes: asked for again now and then, and used as it was when nobody answers)
        const bool stale = !file.empty() && osm_stale(file);
        if (!stale) read_kept(file);
        if (t.empty()) {
            const std::string ask = "[out:json][timeout:120];(" + body + ")->.a;.a out body;.a >;out skel qt;way.a[highway]->.w;"
                                    "(rel(bw.w)[type=route][route~\"^(bus|trolleybus|minibus)$\"];rel(bw.w)[type=restriction];);out body;"; // (the lines on those streets, without their ways; the turns not allowed)
            for (;;) {
                t = overpass(ask, err, &job, spare ? 1 : 3);
                const fs::path old = [&] { // (without the towers and depots, or without the camp sites, the beaches, or the kerbs either)
                    if (stale) return file;
                    if (const auto near_ = named("v12"); !near_.empty() && fs::exists(near_, ec)) return near_; // (without the platforms and tram stops)
                    if (const auto near_ = named("v11"); !near_.empty() && fs::exists(near_, ec)) return near_;
                    if (const auto near_ = named("v10"); !near_.empty() && fs::exists(near_, ec)) return near_;
                    const auto last = named("v9");
                    return !last.empty() && fs::exists(last, ec) ? last : named("v8");
                }();
                if (!t.empty() || spare || servers_rest().empty() || (!old.empty() && fs::exists(old, ec))) break;
                // all of them asked for time: it is waited for, saying until when, and can be cancelled
                const std::string before = job.snapshot().stage;
                std::string said;
                for (auto rest = servers_rest(); !rest.empty(); rest = servers_rest()) {
                    if (job.snapshot().stage != rest) job.set(rest);
                    said = rest;
                    if (!pause(1000, &job)) return false;
                }
                if (job.snapshot().stage == said && before != said) job.set(before);
            }
            if (!t.empty() && parse_osm_json(t, d)) {
                write_cache_atomic(file, t);
            } else if (t.clear(), d = {}, stale ? read_kept(file) : void(), t.empty() ? read_kept(named("v12")) : void(), t.empty() ? read_kept(named("v11")) : void(), t.empty() ? read_kept(named("v10")) : void(), t.empty() ? read_kept(named("v9")) : void(), t.empty() ? read_kept(named("v8")) : void(); !t.empty()) {
                err.clear(); // (nobody answers: as it was fetched before, without the beaches, or the kerbs and islands)
            } else if (from_region(err)) {
                err.clear();
            } else if (job.cancelled() || no_servers()) {
                std::lock_guard<std::mutex> lk(mu);
                all_err = err;
                return false;
            } else {
                // Providers down: OSM API 0.6 last resort, one box at a time.
                // Dense city tiles can exceed its node limit (HTTP 400): split
                // that box in four (twice at most), cache every sub-box, and
                // never promote a partial answer. Retry-After is respected.
                t.clear();
                std::function<bool(const Box&, int)> api_box = [&](const Box& b, int depth) -> bool {
                    if (job.cancelled()) return false;
                    char u[256];
                    std::snprintf(u, sizeof(u), "https://api.openstreetmap.org/api/0.6/map.json?bbox=%.5f,%.5f,%.5f,%.5f", b.w,
                                  b.s, b.e, b.n);
                    char fb[64];
                    std::snprintf(fb, sizeof(fb), "box_%016zx.json", std::hash<std::string>{}(u));
                    const fs::path bf = cache.empty() ? fs::path{} : cache / fb;
                    std::string bt;
                    int status = 0;
                    if (!bf.empty() && fs::exists(bf, ec)) {
                        std::ifstream in(bf, std::ios::binary);
                        bt.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
                        { OsmData probe; if (!parse_osm_json(bt, probe)) bt.clear(); else merge(d, std::move(probe)); } // corrupt cache parsed aside: prefix never poisons d
                    }
                    if (bt.empty()) {
                        for (int k = 0; k < 3 && bt.empty(); ++k) {
                            const auto resp = http::http_get(widen(u), kUa);
                            status = resp.status;
                            if (resp.status == 200) bt.assign(resp.body.begin(), resp.body.end());
                            else if (resp.retry_after > 10 || resp.status == 429 || resp.status == 509) break; // (it asked for time: left alone)
                            else if (resp.status == 400) break; // (too dense: split below, hammering does not help)
                            else if (!pause((std::max)(2000 * (k + 1), resp.retry_after * 1000), &job)) return false; // Retry-After honoured
                        }
                        if (!bt.empty()) { OsmData probe; if (parse_osm_json(bt, probe)) { merge(d, std::move(probe)); write_cache_atomic(bf, bt); } else bt.clear(); }
                        else bt.clear();
                    }
                    if (!bt.empty()) return true;
                    if (depth < 2 && status == 400) { // split only "too dense"; transport error (0) splitting multiplies requests and hangs
                        log::info("FEDITOR-RENEW generazione: box OSM API troppo denso, lo divido in quattro e riprovo con calma");
                        const double ms = (b.s + b.n) / 2, mw = (b.w + b.e) / 2;
                        return api_box({b.s, b.w, ms, mw}, depth + 1) && api_box({b.s, mw, ms, b.e}, depth + 1) &&
                               api_box({ms, b.w, b.n, mw}, depth + 1) && api_box({ms, mw, b.n, b.e}, depth + 1);
                    }
                    log::warn("FEDITOR-RENEW generazione: OSM API non ha dato un box (HTTP " + std::to_string(status) + ")");
                    return false;
                };
                for (std::size_t i = g * kPer; i < (std::min)(boxes.size(), (g + 1) * kPer); ++i)
                    if (!api_box(boxes[i], 0)) {
                        std::lock_guard<std::mutex> lk(mu);
                        all_err = err;
                        return false;
                    }
                err.clear();
            }
        }
        std::lock_guard<std::mutex> lk(mu);
        merge(all, std::move(d));
        ++finished; // (count even without a progress callback: the missing-groups error must be exact)
        if (progress) progress(finished, static_cast<int>(total));
        return true;
    };
    // (two at a time: what the public servers put up with from one visitor)
    std::atomic<std::size_t> next{0};
    std::atomic<bool> good{true};
    std::atomic<int> failed_groups{0};
    std::vector<std::thread> th;
    for (std::size_t t = 0; t < (std::min)(total, static_cast<std::size_t>(2)); ++t)
        th.emplace_back([&] {
            for (std::size_t g; good && (g = next++) < total;) {
                try {
                    if (!one(g)) good = false, ++failed_groups;
                } catch (const std::exception& e) {
                    log::warn(std::string("FEDITOR-RENEW generazione: gruppo strade fallito: ") + e.what());
                    good = false, ++failed_groups;
                }
            }
        });
    for (auto& t : th) t.join();
    if (!good && !job.cancelled()) {
        // Never pretend complete: say how much is missing; what did arrive
        // stays in the cache, so a later retry only asks for the rest and
        // does not hammer the mirrors again for the whole map.
        char b[512];
        const int not_tried = static_cast<int>(total) - finished - failed_groups.load();
        std::snprintf(b, sizeof(b),
                      "Mancano le strade di %d gruppi tile su %d (%d falliti, %d non ancora chiesti): i provider OpenStreetMap non hanno risposto e non c'e un respaldo Geofabrik leggibile sul PC. "
                      "La mappa NON e stata generata incompleta; quello gia scaricato resta in cache. Premi «Riprova strade mancanti» in anteprima, oppure scarica una volta sola il respaldo Geofabrik (Zona) e riprova: poi le strade escono dal PC.",
                      static_cast<int>(total) - finished, static_cast<int>(total), failed_groups.load(), not_tried < 0 ? 0 : not_tried);
        log::warn(std::string("FEDITOR-RENEW generazione strade incomplete: ") + b);
        if (all_err.empty()) all_err = b;
        else all_err += "\n" + std::string(b);
    }
    return good;
}

// ---- what the user typed against a line's number ----
namespace {

std::string no_accents(const std::string& s) { // lower case too
    std::string o;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c == 0xC3 && i + 1 < s.size()) {
            const auto d = static_cast<unsigned char>(static_cast<unsigned char>(s[++i]) | 0x20); // (capital -> small)
            if (d >= 0xA0 && d <= 0xA5) o += 'a';
            else if (d >= 0xA8 && d <= 0xAB) o += 'e';
            else if (d >= 0xAC && d <= 0xAF) o += 'i';
            else if (d == 0xB1) o += 'n';
            else if (d >= 0xB2 && d <= 0xB6) o += 'o';
            else if (d >= 0xB9 && d <= 0xBC) o += 'u';
            else o += static_cast<char>(c), o += s[i];
        } else {
            o += static_cast<char>(c < 0x80 ? std::tolower(c) : c);
        }
    }
    return o;
}

bool is_digit(char c) { return c >= '0' && c <= '9'; }
bool is_letter(char c) { return (c >= 'a' && c <= 'z') || static_cast<unsigned char>(c) >= 0x80; }

// Runs of letters and of digits: "Línea 505-R4" -> 505 r 4. The words that say nothing are left out.
std::vector<std::string> tokens(const std::string& text) {
    std::vector<std::string> v;
    const std::string s = no_accents(text);
    for (std::size_t i = 0; i < s.size();) {
        if (!is_digit(s[i]) && !is_letter(s[i])) {
            ++i;
            continue;
        }
        std::size_t k = i;
        while (k < s.size() && (is_digit(s[i]) ? is_digit(s[k]) : is_letter(s[k]))) ++k;
        std::string w = s.substr(i, k - i);
        i = k;
        if (w == "linea" || w == "line" || w == "linha" || w == "ligne" || w == "linie" || w == "bus" || w == "colectivo" || w == "interno") continue;
        if (w == "ramal" || w == "ram") w = "r";
        v.push_back(std::move(w));
    }
    return v;
}

// "505 Ramal 4", "505R4", "505/4" -> "505r4"; "8 A" -> "8a"
std::string ref_key(const std::string& ref) {
    std::string o;
    for (const auto& w : tokens(ref)) {
        if (!o.empty() && is_digit(o.back()) && is_digit(w[0])) o += 'r';
        o += w;
    }
    return o;
}

// The number a line's branches share: "505r4" -> "505"; "m10" (nothing but its own name) stays.
std::string base_of(const std::string& key) {
    if (key.empty() || !is_digit(key[0])) return key;
    std::size_t n = 0;
    while (n < key.size() && is_digit(key[n])) ++n;
    return key.substr(0, n);
}

// does the text name the branch (what the key has after its number: "a", "r4")?
bool names_branch(const std::string& text, const std::string& branch) {
    std::string b = branch;
    if (b.size() > 1 && b[0] == 'r' && is_digit(b[1])) b.erase(0, 1);
    const auto v = tokens(text);
    for (std::size_t i = 1; i < v.size(); ++i)
        if (v[i] == b && (v[i - 1] == "r" || (is_letter(b[0]) && is_digit(v[i - 1][0])))) return true;
    return false;
}

// 0 the very line, 1 a branch of it, 2 its number is, and its name says that branch, 3 only its number is, 9 another line
int rank_of(const std::string& ref, const std::string& text, const std::string& want) {
    if (want.empty()) return 1;
    const std::string key = ref_key(ref);
    if (key.empty()) return 9;
    if (key == want) return 0;
    if (key.size() > want.size() && key.compare(0, want.size(), want) == 0) {
        const char last = want.back(), next = key[want.size()];
        if (is_digit(last) ? !is_digit(next) : is_digit(next) || next == 'r') return 1;
    }
    const std::string base = base_of(want);
    if (base == want || base_of(key) != base) return 9;
    return names_branch(text, want.substr(base.size())) ? 2 : 3;
}

std::string trimmed(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && static_cast<unsigned char>(s[a]) <= 32) ++a;
    while (b > a && static_cast<unsigned char>(s[b - 1]) <= 32) --b;
    return s.substr(a, b - a);
}
// On one line, and not a paragraph.
std::string short_text(std::string s) {
    for (char& c : s)
        if (static_cast<unsigned char>(c) < 32) c = ' ';
    s = trimmed(s);
    if (s.size() <= 160) return s;
    std::size_t n = 160;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return trimmed(s.substr(0, n));
}
// Is it a name, and not "A" or "Ramal 2"?
bool says_where(const std::string& t, int letters = 6) {
    for (const auto& w : tokens(t))
        if (is_letter(w[0])) letters -= static_cast<int>(w.size());
    return letters <= 0;
}
// A route's number (its name, where it has none) and where its agency says it goes.
std::pair<std::string, std::string> route_name(const std::string& shorty, const std::string& longy, const std::string& desc) {
    const std::string l = trimmed(longy), d = trimmed(desc), s = short_text(shorty);
    const bool code = l.find(' ') == std::string::npos && !d.empty(); // ("JNAMBA084": its name is in the description)
    const std::string n = short_text(code ? d : l);
    return s.empty() ? std::pair{n, std::string()} : std::pair{s, n};
}
bool bus_type(const std::string& type) { // (GTFS route_type; none: a bus)
    const int t = std::atoi(type.c_str());
    return type.empty() || t == 3 || t == 11 || (t >= 200 && t < 300) || (t >= 700 && t < 900); // (2xx: coaches, 8xx: trolleybuses)
}
// The number a line goes by. Curitiba's file has it as the route's id and nowhere else ("303", "Centenário / C. Comprido").
std::string number_of_route(const std::string& shorty, const std::string& id, const std::string& longy) {
    if (!trimmed(shorty).empty()) return shorty;
    const std::string i = trimmed(id), l = trimmed(longy);
    const auto digit = [](char c) { return is_digit(c); };
    if (i.size() < 3 || i.size() > 5 || l.empty() || std::none_of(i.begin(), i.end(), digit) || std::any_of(l.begin(), l.end(), digit)) return shorty;
    return std::all_of(i.begin(), i.end(), [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }) ? i : shorty;
}

double metres(double la, double lo, double la2, double lo2) {
    return std::hypot((la2 - la) * 111195.0, (lo2 - lo) * 111195.0 * std::cos(la * 0.0174533));
}

// one place of a Nominatim reply
struct Place {
    std::string cls, name, town, state, country, cc;
    double la = 0, lo = 0, bb[4]{};
};
Place read_place(Reader& r) {
    Place p;
    std::map<std::string, std::string> a;
    r.object([&](const std::string& k) {
        if (k == "class" || k == "category") p.cls = r.str();
        else if (k == "name") p.name = r.str();
        else if (k == "lat") p.la = std::strtod(r.str().c_str(), nullptr);
        else if (k == "lon") p.lo = std::strtod(r.str().c_str(), nullptr);
        else if (k == "boundingbox") {
            int i = 0;
            r.array([&] {
                const double v = std::strtod(r.str().c_str(), nullptr);
                if (i < 4) p.bb[i++] = v;
            });
        } else if (k == "address") r.object([&](const std::string& ak) { a[ak] = r.str(); });
        else r.skip();
    });
    for (const char* k : {"city", "town", "village", "municipality", "county", "state_district", "state"})
        if (p.town.empty() && !a[k].empty()) p.town = a[k];
    p.state = a["state"].empty() ? a["province"] : a["state"];
    p.country = a["country"];
    p.cc = a["country_code"];
    for (auto& c : p.cc) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return p;
}

// (its rules: no more than one request a second)
http::HttpResponse nominatim(const std::string& what) {
    if (const auto t = kept_answer(what, 90); !t.empty()) {
        http::HttpResponse k;
        k.status = 200;
        k.body.assign(t.begin(), t.end());
        return k;
    }
    static std::mutex mu;
    static std::chrono::steady_clock::time_point last{};
    std::lock_guard<std::mutex> lk(mu);
    const auto next = last + std::chrono::milliseconds(1100);
    if (std::chrono::steady_clock::now() < next) std::this_thread::sleep_until(next);
    auto r = http::http_get(widen("https://nominatim.openstreetmap.org/" + what), kUa);
    last = std::chrono::steady_clock::now();
    if (r.status == 200 && r.body.size() > 2) keep_answer(what, std::string(r.body.begin(), r.body.end()));
    return r;
}

LineVariant variant_of(const ORelation& r) {
    LineVariant v;
    v.osm_id = r.id;
    v.ref = tag(r.tags, "ref");
    v.name = tag(r.tags, "name");
    v.from = tag(r.tags, "from");
    v.to = tag(r.tags, "to");
    v.op = tag(r.tags, "operator");
    v.network = tag(r.tags, "network");
    v.km = std::strtod(tag(r.tags, "distance").c_str(), nullptr);
    if (v.km < 0 || v.km > 2000) v.km = 0;
    int stop = 0, platform = 0;
    for (const auto& m : r.members) stop += m.role.rfind("stop", 0) == 0, platform += m.role.rfind("platform", 0) == 0;
    v.stops = (std::max)(stop, platform);
    if (v.from.empty() || v.to.empty()) { // "Línea 8: La Boca → Liniers"
        std::string s = v.name;
        if (const auto c = s.find(": "); c != std::string::npos) s = s.substr(c + 2);
        for (const char* sep : {"=>", "→", "->"}) {
            const auto a = s.find(sep), b = s.rfind(sep);
            if (a == std::string::npos) continue;
            const auto trim = [](std::string t) {
                while (!t.empty() && t.front() == ' ') t.erase(0, 1);
                while (!t.empty() && t.back() == ' ') t.pop_back();
                return t;
            };
            if (v.from.empty()) v.from = trim(s.substr(0, a));
            if (v.to.empty()) v.to = trim(s.substr(b + std::strlen(sep)));
            break;
        }
    }
    return v;
}

// From where to where, for the ones that do not say it: their first and last stop, else street. And the town each
// company's line is in, where the search found more than one.
void fill_ends(std::vector<LineVariant>& v, const OsmData& d, const std::string& place) {
    std::map<std::int64_t, std::pair<OMember, OMember>> ends; // relation -> first, last
    std::set<std::int64_t> nodes, ways;
    for (const auto& l : v) {
        const auto it = d.rels.find(l.osm_id);
        if (it == d.rels.end() || ends.size() >= 120) continue;
        std::vector<const OMember*> of[3]; // stops, platforms, streets
        for (const auto& m : it->second.members) {
            if (m.role.rfind("stop", 0) == 0 && m.type == 'n') of[0].push_back(&m);
            else if (m.role.rfind("platform", 0) == 0 && m.type == 'n') of[1].push_back(&m);
            else if (m.type == 'w' && m.role.rfind("platform", 0) != 0) of[2].push_back(&m);
        }
        for (const auto& s : of)
            if (!s.empty()) {
                ends[l.osm_id] = {*s.front(), *s.back()};
                for (const auto* m : {s.front(), s.back()}) (m->type == 'n' ? nodes : ways).insert(m->ref);
                break;
            }
    }
    std::set<std::string> who;
    for (const auto& l : v) who.insert(no_accents(l.op.empty() ? l.network : l.op));
    const bool lacks = std::any_of(v.begin(), v.end(), [](const auto& l) { return l.from.empty() || l.to.empty(); });
    OsmData e;
    if (!ends.empty() && (lacks || who.size() > 1)) {
        const auto list = [](const std::set<std::int64_t>& s) {
            std::string o;
            for (const auto id : s) o += (o.empty() ? "" : ",") + std::to_string(id);
            return o;
        };
        std::string err, q = "[out:json][timeout:30];(";
        if (!nodes.empty()) q += "node(id:" + list(nodes) + ");";
        if (!ways.empty()) q += "way(id:" + list(ways) + ");";
        const auto t = overpass_quick(q + ");out body;", err);
        if (!t.empty()) (void)parse_osm_json(t, e);
    }
    const auto name_of = [&](const OMember& m) -> std::string {
        if (m.type == 'n') {
            const auto it = e.nodes.find(m.ref);
            return it == e.nodes.end() ? std::string() : tag(it->second.tags, "name");
        }
        const auto it = e.ways.find(m.ref);
        return it == e.ways.end() ? std::string() : tag(it->second.tags, "name");
    };
    std::map<std::string, std::string> town; // of each company
    for (auto& l : v) {
        l.place = place;
        const auto it = ends.find(l.osm_id);
        if (it == ends.end()) continue;
        if (l.from.empty()) l.from = name_of(it->second.first);
        if (l.to.empty()) l.to = name_of(it->second.second);
        if (who.size() < 2) continue;
        const std::string k = no_accents(l.op.empty() ? l.network : l.op);
        auto at = town.find(k);
        if (at == town.end()) {
            const auto n = e.nodes.find(it->second.first.ref);
            if (it->second.first.type != 'n' || n == e.nodes.end() || town.size() >= 5) continue;
            char u[160];
            std::snprintf(u, sizeof(u), "reverse?format=json&zoom=10&addressdetails=1&lat=%.4f&lon=%.4f", n->second.lat, n->second.lon);
            const auto r = nominatim(u);
            const std::string t(r.body.begin(), r.body.end());
            std::string name;
            if (r.status == 200) {
                Reader rd{t.data(), t.data() + t.size()};
                const Place p = read_place(rd);
                if (!p.town.empty()) name = p.town + (p.country.empty() ? "" : ", " + p.country);
            }
            at = town.emplace(k, name).first;
        }
        if (!at->second.empty()) l.place = at->second;
    }
}

} // namespace

int line_rank(const LineVariant& v, const std::string& line) { return rank_of(v.ref, v.name, ref_key(line)); }
std::string plain_text(const std::string& s) { return no_accents(s); }

std::vector<CityHit> find_cities(const std::string& city, std::string& err, const std::string& cc) {
    std::vector<CityHit> out;
    err.clear();
    const auto g = nominatim("search?format=json&addressdetails=1&limit=8&q=" + url_escape(city) + (cc.empty() ? "" : "&countrycodes=" + lower(cc)));
    if (g.status != 200) {
        err = tr_lit("No se pudo buscar la ciudad (sin conexión?)");
        return out;
    }
    const std::string gt(g.body.begin(), g.body.end());
    Reader r{gt.data(), gt.data() + gt.size()};
    std::vector<Place> all;
    r.array([&] { all.push_back(read_place(r)); });
    // (a street or a shop called like it only counts where no town is)
    const bool towns = std::any_of(all.begin(), all.end(), [](const Place& p) { return p.cls == "boundary" || p.cls == "place"; });
    for (const auto& p : all) {
        if (towns && p.cls != "boundary" && p.cls != "place") continue;
        if (p.bb[1] <= p.bb[0] || p.bb[3] <= p.bb[2]) continue;
        CityHit h;
        const std::string own = p.name.empty() ? p.town : p.name;
        h.name = own;
        if (!p.state.empty() && no_accents(p.state) != no_accents(own)) h.name += ", " + p.state;
        if (!p.country.empty() && p.country != own) h.name += ", " + p.country;
        h.country = p.country, h.cc = p.cc;
        h.lat = p.la, h.lon = p.lo;
        h.s = p.bb[0], h.n = p.bb[1], h.w = p.bb[2], h.e = p.bb[3];
        // (the town, its district and its province come one by one: the first of them is enough)
        const bool had = std::any_of(out.begin(), out.end(), [&](const CityHit& o) {
            return o.cc == h.cc && (o.name == h.name || metres(o.lat, o.lon, h.lat, h.lon) < 40000 ||
                                    (o.lat > h.s && o.lat < h.n && o.lon > h.w && o.lon < h.e));
        });
        if (!had) out.push_back(std::move(h));
    }
    if (out.empty()) err = tr_lit("No encuentro esa ciudad");
    return out;
}

// The relations to ask for: given the kinds ("bus|trolleybus"), those of a city with that number or name.
static std::function<std::string(const std::string&)> line_query(const CityHit& city, const std::string& line) {
    const std::string want = ref_key(line), base = base_of(want); // (none: every line of the city)
    // (a province or a country is too large to look through: ~60 km round its middle)
    const double cla = (city.s + city.n) * 0.5, clo = (city.w + city.e) * 0.5;
    const double hla = (std::clamp)((city.n - city.s) * 0.5, 0.04, 0.30), hlo = (std::clamp)((city.e - city.w) * 0.5, 0.05, 0.38);
    std::string re; // the line's number with anything but a digit round it; a name ("M10", "Expreso A") with its gaps free
    if (want.empty()) re.clear();
    else if (is_digit(base[0])) re = "(^|[^0-9])" + base + "([^0-9]|$)";
    else {
        re = "^[^0-9]*";
        const auto w = tokens(line);
        for (std::size_t i = 0; i < w.size(); ++i) re += (i ? "[^0-9A-Za-z]*" : "") + w[i];
    }
    char box[96];
    std::snprintf(box, sizeof(box), "(%.4f,%.4f,%.4f,%.4f)", cla - hla, clo - hlo, cla + hla, clo + hlo);
    return [want, re, box = std::string(box)](const std::string& kinds) {
        const std::string kind = "relation[type=route][route~\"^(" + kinds + ")$\"]";
        return want.empty() ? kind + box + ";" : kind + "[ref~\"" + re + "\",i]" + box + ";" + kind + "[!ref][name~\"" + re + "\",i]" + box + ";";
    };
}

std::vector<LineVariant> search_lines(const CityHit& city, const std::string& line, std::string& err) {
    std::vector<LineVariant> out;
    err.clear();
    const std::string want = ref_key(line), base = base_of(want);
    const auto t = overpass_quick("[out:json][timeout:40];(" + line_query(city, line)("bus|trolleybus|minibus") + ");out body;", err);
    if (t.empty()) return out;
    OsmData d;
    if (!parse_osm_json(t, d)) {
        err = tr_lit("Respuesta ilegible de OpenStreetMap");
        return out;
    }
    err.clear();
    std::vector<std::pair<int, LineVariant>> all;
    int best = 9;
    for (const auto& [id, r] : d.rels) {
        auto v = variant_of(r);
        if (v.ref.empty()) { // (its number is in its name)
            const auto w = tokens(v.name.substr(0, v.name.find(':')));
            v.ref = !base.empty() && is_digit(base[0]) && std::find(w.begin(), w.end(), base) != w.end() ? base : v.name.substr(0, v.name.find(':'));
        }
        const int k = want.empty() ? 0 : rank_of(v.ref, v.name + " " + tag(r.tags, "description") + " " + tag(r.tags, "local_ref"), want);
        if (k > 3) continue;
        best = (std::min)(best, k);
        all.emplace_back(k, std::move(v));
    }
    if (best < 3) std::erase_if(all, [](const auto& a) { return a.first == 3; }); // (other branches: only where that one is not there)
    std::sort(all.begin(), all.end(), [](const auto& a, const auto& c) {
        return std::tie(a.first, a.second.op, a.second.ref, a.second.name, a.second.osm_id) < std::tie(c.first, c.second.op, c.second.ref, c.second.name, c.second.osm_id);
    });
    std::set<std::string> had; // (the same way drawn twice)
    for (auto& [k, v] : all)
        if (had.insert(no_accents(ref_key(v.ref) + "|" + v.op + "|" + v.from + "|" + v.to + "|" + v.name)).second) out.push_back(std::move(v));
    fill_ends(out, d, city.name);
    for (auto& v : out) v.cc = city.cc;
    if (out.empty()) err = want.empty() ? tr_lit("No encontré líneas de colectivo en esa ciudad: probá con la ciudad grande más cercana") : tr_lit("OpenStreetMap no tiene esa línea ahí; probá con un archivo GTFS de la ciudad");
    return out;
}

std::int64_t pasted_relation(const std::string& s) {
    const auto at = s.find("relation/");
    if (at != std::string::npos) return std::strtoll(s.c_str() + at + 9, nullptr, 10);
    if (s.size() >= 6 && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c); })) return std::strtoll(s.c_str(), nullptr, 10);
    return 0;
}

std::vector<LineVariant> rail_line(const std::string& link, const std::string& from, const std::string& to, std::string& err) {
    err.clear();
    const std::int64_t id = pasted_relation(link);
    OsmData d;
    if (id <= 0) return err = tr_lit("Falta pegar el link o el número de la relación."), std::vector<LineVariant>{};
    if (!fetch_relation(id, d, err, nullptr)) return {};
    if (tag(d.rels.at(id).tags, "type") == "route_master") return err = tr_lit("Esa relación junta varios recorridos: pegá el link de uno de ellos."), std::vector<LineVariant>{};
    if (!rail_route(d.rels.at(id))) return err = tr_lit("Ese link no es de un tren ni de un tranvía."), std::vector<LineVariant>{};
    const auto metres_of = [](const OsmData& o, const std::vector<std::int64_t>& n) {
        double m = 0;
        for (std::size_t i = 1; i < n.size(); ++i) m += metres(o.nodes.at(n[i - 1]).lat, o.nodes.at(n[i - 1]).lon, o.nodes.at(n[i]).lat, o.nodes.at(n[i]).lon);
        return m;
    };
    const auto say = [&](LineVariant& v, const OsmData& o, const std::vector<std::int64_t>& n) {
        v.rail = true;
        v.km = metres_of(o, n) / 1000;
        if (v.ref.empty()) v.ref = tr_lit("Tren");
        if (!v.cut_from.empty() || v.turned) v.from = v.cut_from.empty() ? v.from : v.cut_from;
        if (!v.cut_to.empty()) v.to = v.cut_to;
        if (!v.from.empty() && !v.to.empty()) v.name = v.ref + ": " + v.from + " -> " + v.to;
        const auto& q = o.nodes.at(n[n.size() / 2]);
        v.lat = q.lat, v.lon = q.lon;
    };
    auto there = variant_of(d.rels.at(id));
    there.cut_from = from, there.cut_to = to;
    std::vector<std::string> stations;
    const auto n = rail_nodes(d, there, &stations);
    if (n.empty()) {
        err = tr_lit("Ese recorrido no va de una de esas estaciones a la otra. Las que tiene, en su orden: ");
        for (std::size_t i = 0; i < stations.size(); ++i) err += (i ? ", " : "") + stations[i];
        return {};
    }
    say(there, d, n);
    // the way back: another way of the same line that goes from the one to the other, else the same track turned
    LineVariant back = there;
    bool own = false;
    std::string e2;
    if (const auto t = overpass_quick("[out:json][timeout:30];relation(" + std::to_string(id) + ");relation(br)[type=route_master];relation(r);out body;", e2); !t.empty()) {
        OsmData m;
        (void)parse_osm_json(t, m);
        const std::string a = plain_text(there.from), b = plain_text(there.to);
        double best = 0.25;
        int asked = 0;
        for (const auto& [k, r] : m.rels) {
            auto v = variant_of(r);
            const std::string all = plain_text(v.name + " " + v.from + " " + v.to + " " + tag(r.tags, "via"));
            if (k == id || a.empty() || b.empty() || all.find(a) == std::string::npos || all.find(b) == std::string::npos || asked >= 5) continue;
            OsmData o;
            ++asked;
            if (!fetch_relation(k, o, e2, nullptr)) continue;
            v.cut_from = to.empty() && plain_text(v.from).find(b) != std::string::npos ? std::string() : there.to;
            v.cut_to = from.empty() && plain_text(v.to).find(a) != std::string::npos ? std::string() : there.from;
            const auto w = rail_nodes(o, v);
            if (w.empty()) continue;
            const double off = std::fabs(metres_of(o, w) / 1000 / there.km - 1);
            if (off >= best) continue;
            best = off, own = true;
            say(v, o, w);
            back = std::move(v);
        }
    }
    if (!own) {
        back.turned = true;
        std::swap(back.from, back.to); // (the cut stays as it is: it is the track that is turned)
        back.name = back.ref + ": " + back.from + " -> " + back.to;
    }
    return {std::move(there), std::move(back)};
}

std::vector<LineVariant> search_lines(const std::string& city, const std::string& line, std::string& err) {
    std::vector<LineVariant> out;
    err.clear();
    // a relation link or number
    for (const auto* s : {&city, &line}) {
        const std::int64_t id = pasted_relation(*s);
        if (id <= 0) continue;
        OsmData d;
        if (!fetch_relation(id, d, err, nullptr)) return out;
        const auto& r = d.rels.at(id);
        if (tag(r.tags, "type") == "route_master") {
            std::string q = "[out:json][timeout:40];relation(id:";
            for (std::size_t i = 0; i < r.members.size(); ++i) q += (i ? "," : "") + std::to_string(r.members[i].ref);
            const auto t = overpass(q + ");out body;", err, nullptr);
            OsmData m;
            if (!t.empty()) parse_osm_json(t, m);
            for (const auto& [k, x] : m.rels) out.push_back(variant_of(x));
        } else {
            out.push_back(variant_of(r));
            if (!d.nodes.empty()) out.back().lat = d.nodes.begin()->second.lat, out.back().lon = d.nodes.begin()->second.lon;
        }
        return out;
    }
    if (city.empty() || line.empty()) {
        err = tr_lit("Poné la ciudad y la línea");
        return out;
    }
    const auto hits = find_cities(city, err);
    return hits.empty() ? out : search_lines(hits[0], line, err);
}

// ---- GTFS (.zip of .txt tables) ----
namespace {

std::vector<std::string> csv_row(const char*& p, const char* e) {
    std::vector<std::string> out(1);
    bool q = false;
    while (p < e) {
        const char c = *p++;
        if (q) {
            if (c == '"') {
                if (p < e && *p == '"') out.back() += '"', ++p;
                else q = false;
            } else out.back() += c;
        } else if (c == '"') q = true;
        else if (c == ',') out.emplace_back();
        else if (c == '\n') break;
        else if (c != '\r') out.back() += c;
    }
    return out;
}

struct Zip {
    mz_zip_archive z{};
    bool ok = false;
    std::string raw;
    explicit Zip(const fs::path& p) {
        FILE* f = nullptr;
#ifdef _WIN32
        _wfopen_s(&f, p.c_str(), L"rb");
#else
        f = omsi::safe_crt::fopen(p.string().c_str(), "rb");
#endif
        if (!f) return;
        file = f;
        ok = mz_zip_reader_init_cfile(&z, f, 0, 0) != 0;
    }
    ~Zip() {
        if (ok) mz_zip_reader_end(&z);
        if (file) std::fclose(file);
    }
    FILE* file = nullptr;
    int find(const char* name) {
        int idx = -1;
        for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&z); ++i) {
            char fn[512];
            if (!mz_zip_reader_get_filename(&z, i, fn, sizeof(fn))) continue; // overlong name: never match a truncated one
            const std::string s = lower(fn);
            if (s == name || (s.size() > std::strlen(name) && s.compare(s.size() - std::strlen(name) - 1, std::string::npos,
                                                                          std::string("/") + name) == 0))
                idx = static_cast<int>(i);
        }
        return idx;
    }
    std::string whole(const char* name, std::uint64_t most) { // a table as it is ("" over so many bytes packed)
        const int i = find(name);
        mz_zip_archive_file_stat st{};
        if (i < 0 || !mz_zip_reader_file_stat(&z, static_cast<mz_uint>(i), &st) || st.m_comp_size > most ||
            st.m_uncomp_size > (std::max)(most * 32, std::uint64_t{64} << 20)) return {}; // zip-bomb guard
        std::size_t n = 0;
        void* m = mz_zip_reader_extract_to_heap(&z, static_cast<mz_uint>(i), &n, 0);
        std::string o;
        if (m) o.assign(static_cast<const char*>(m), n), mz_free(m);
        return o;
    }
    std::uint64_t size_of(const char* name) { // unpacked
        const int i = find(name);
        mz_zip_archive_file_stat st{};
        return i >= 0 && mz_zip_reader_file_stat(&z, static_cast<mz_uint>(i), &st) ? st.m_uncomp_size : 0;
    }
    // The wanted columns of a big table, as they stand in the file. Rows with a comma inside quotes before the last of them
    // are not for this.
    bool lines(const char* name, const std::vector<std::string>& cols, const std::function<bool(const std::string_view*)>& f) {
        const int idx = find(name);
        if (idx < 0) return false;
        auto* it = mz_zip_reader_extract_iter_new(&z, static_cast<mz_uint>(idx), 0);
        if (!it) return false;
        std::string buf;
        std::vector<int> want;
        std::vector<std::string_view> v(cols.size());
        std::size_t last = 0; // the last column wanted
        bool go = true;
        for (std::size_t keep = 0; go;) {
            buf.erase(0, buf.size() - keep);
            buf.resize(keep + (1u << 20));
            const std::size_t got = mz_zip_reader_extract_iter_read(it, buf.data() + keep, 1u << 20);
            buf.resize(keep + got);
            if (!got) buf += '\n';
            const char *p = buf.data(), *e = p + buf.size();
            while (go && p < e) {
                const char* n = static_cast<const char*>(std::memchr(p, '\n', static_cast<std::size_t>(e - p)));
                if (!n) break;
                const char* a = p;
                p = n + 1;
                if (want.empty()) {
                    if (n - a >= 3 && std::memcmp(a, "\xEF\xBB\xBF", 3) == 0) a += 3;
                    const char* q = a;
                    for (auto h : csv_row(q, n)) {
                        while (!h.empty() && (h.back() == ' ' || h.back() == '\r')) h.pop_back();
                        const auto k = std::find(cols.begin(), cols.end(), h);
                        want.push_back(k == cols.end() ? -1 : static_cast<int>(k - cols.begin()));
                        if (want.back() >= 0) last = want.size() - 1;
                    }
                    continue;
                }
                for (auto& s : v) s = {};
                for (std::size_t c = 0; c <= last && a <= n; ++c) {
                    const char* m = static_cast<const char*>(std::memchr(a, ',', static_cast<std::size_t>(n - a)));
                    const char* z1 = m ? m : n;
                    if (want[c] >= 0) {
                        const char *x = a, *y = z1;
                        while (y > x && (y[-1] == '\r' || y[-1] == '"' || y[-1] == ' ')) --y;
                        while (x < y && (*x == '"' || *x == ' ')) ++x;
                        v[static_cast<std::size_t>(want[c])] = {x, static_cast<std::size_t>(y - x)};
                    }
                    a = z1 + 1;
                }
                go = v[0].empty() || f(v.data());
            }
            if (!got) break;
            keep = static_cast<std::size_t>(e - p);
        }
        mz_zip_reader_extract_iter_free(it);
        return true;
    }
    // rows of a table through a callback: columns by name (missing = "")
    bool table(const char* name, const std::vector<std::string>& cols,
               const std::function<bool(const std::vector<std::string>&)>& f) {
        const int idx = find(name);
        if (idx < 0) return false;
        // read as it unpacks: a city's stop_times.txt has more than a gigabyte
        auto* it = mz_zip_reader_extract_iter_new(&z, static_cast<mz_uint>(idx), 0);
        if (!it) return false;
        std::string buf;
        std::vector<int> want; // the table's column -> the wanted one
        std::vector<std::string> v(cols.size());
        bool first = true, more = true, go = true;
        std::size_t at = 0;
        while (go) {
            // up to the last whole line there is
            std::size_t end = more ? std::string::npos : buf.size();
            if (more) {
                buf.erase(0, at);
                at = 0;
                const std::size_t had = buf.size();
                buf.resize(had + (1u << 20));
                const std::size_t got = mz_zip_reader_extract_iter_read(it, buf.data() + had, 1u << 20);
                buf.resize(had + got);
                more = got > 0;
                if (first && buf.size() >= 3 && std::memcmp(buf.data(), "\xEF\xBB\xBF", 3) == 0) at = 3;
                bool q = false;
                for (std::size_t i = at; i < buf.size(); ++i) {
                    if (buf[i] == '"') q = !q;
                    else if (buf[i] == '\n' && !q) end = i + 1;
                }
                if (!more) end = buf.size();
                if (end == std::string::npos) continue;
            }
            const char *p = buf.data() + at, *e = buf.data() + end;
            if (first && p < e) {
                first = false;
                for (auto h : csv_row(p, e)) {
                    while (!h.empty() && h.back() == ' ') h.pop_back();
                    const auto k = std::find(cols.begin(), cols.end(), h);
                    want.push_back(k == cols.end() ? -1 : static_cast<int>(k - cols.begin()));
                }
            }
            while (p < e && go) {
                for (auto& s : v) s.clear();
                std::size_t c = 0;
                bool q = false;
                for (; p < e; ++p) {
                    const char ch = *p;
                    std::string* to = c < want.size() && want[c] >= 0 ? &v[static_cast<std::size_t>(want[c])] : nullptr;
                    if (q) {
                        if (ch != '"') {
                            if (to) *to += ch;
                        } else if (p + 1 < e && p[1] == '"') {
                            if (to) *to += '"';
                            ++p;
                        } else {
                            q = false;
                        }
                    } else if (ch == '"') q = true;
                    else if (ch == ',') ++c;
                    else if (ch == '\n') break;
                    else if (ch != '\r' && to) *to += ch;
                }
                if (p < e) ++p;
                go = f(v);
            }
            at = end;
            if (!more) break;
        }
        mz_zip_reader_extract_iter_free(it);
        return true;
    }
};

// The Mobility Database's list of the agencies' files of the whole world, kept two weeks.
std::string catalogue_text(const fs::path& cache) {
    static std::mutex mu; // (asked for twice at once: one fetches it)
    std::lock_guard<std::mutex> lk(mu);
    std::error_code ec;
    fs::create_directories(cache, ec);
    const fs::path file = cache / "feeds_v2.csv";
    const auto t = fs::last_write_time(file, ec);
    if (ec || fs::file_time_type::clock::now() - t > std::chrono::hours(24 * 14)) (void)http::http_get_file(L"https://files.mobilitydatabase.org/feeds_v2.csv", file);
    std::ifstream in(file, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

// the ones the catalogue has not: a region's own open data (its daily copy at Transitous first, whose server answers
// from everywhere)
struct Own {
    const char *id, *provider, *place, *cc, *url, *page, *license;
    double s, n, w, e;
};
constexpr Own kOwn[] = {
    {"liguria-atc", "ATC Esercizio", "La Spezia, Liguria", "IT", "https://api.transitous.org/gtfs/it_liguria-atc-esercizio.gtfs.zip",
     "https://dati.regione.liguria.it/api/3/action/package_show?id=ds-640", "CC BY 4.0 - Regione Liguria", 44.04, 44.41, 9.50, 10.06},
    {"liguria-rt", "Riviera Trasporti", "Imperia, Liguria", "IT", "https://api.transitous.org/gtfs/it_liguria-riviera-transporti.gtfs.zip",
     "https://dati.regione.liguria.it/api/3/action/package_show?id=ds-639", "CC BY 4.0 - Regione Liguria", 43.76, 44.15, 7.49, 8.25},
    {"liguria-tpl", "TPL Linea", "Savona, Liguria", "IT", "", "https://dati.regione.liguria.it/api/3/action/package_show?id=ds-638", "CC BY 4.0 - Regione Liguria", 43.95,
     44.55, 8.00, 8.70},
    // Lombardia (Ovi, 2026-12-29): the zone list only had ATM/AirPullman/Movibus/NET/STAV/Lombardy.
    // Trenord publishes an official GTFS (dati.lombardia.it, CC BY 4.0): add it here so the core line
    // finder indexes it, not only the historical window. STAR/AGI/AddaBus/APAM/Linee Lecco publish
    // NeTEx via the national NAP and/or PDF timetables, Arriva/ASF only BusOne community GTFS in the
    // Mobility Database catalogue: no official direct GTFS zip verified, so no invented feed here;
    // their verified catalogue/site/PDF links are in route_import_window.cpp (More options) and
    // tools/operator_registry.py.
    {"lombardia-trenord", "Trenord", "Lombardia", "IT",
     "https://www.dati.lombardia.it/download/3z4k-mxz9/application%2Fzip", "https://www.trenord.it/",
     "CC BY 4.0 - Regione Lombardia / Trenord", 44.68, 46.65, 8.48, 11.42},
};

std::string zip_on_page(const std::string& t) { // (the first one)
    const auto z = t.find(".zip\"");
    const auto a = z == std::string::npos ? z : t.rfind('"', z);
    return a != std::string::npos && t.compare(a + 1, 4, "http") == 0 ? t.substr(a + 1, z + 4 - a - 1) : std::string();
}

fs::path feed_file(const Feed& f, const fs::path& cache) {
    std::string n;
    for (const char c : f.id) n += std::isalnum(static_cast<unsigned char>(c)) ? c : '_';
    return cache / ("gtfs_" + n + ".zip");
}

// False: not fetched (what was there before stays).
bool fetch_feed(const Feed& f, const fs::path& file, std::string& err, std::atomic<std::uint64_t>& progress, const std::atomic<bool>& stop) {
    const auto fetch = [&](const std::string& url) {
        return http::http_get_file(widen(url), file, [&](std::uint64_t got, std::uint64_t) {
            progress = got;
            return !stop;
        });
    };
    const auto good = [](const http::HttpResponse& r) { return r.status == 200 && r.error.empty(); };
    http::HttpResponse r;
    if (!f.url.empty()) r = fetch(f.url);
    if (good(r)) return true;
    if (!f.page.empty() && !stop) {
        const auto page = http::http_get(widen(f.page));
        if (const auto url = zip_on_page(std::string(page.body.begin(), page.body.end())); !url.empty()) r = fetch(url);
        if (good(r)) return true;
    }
    err = std::string(tr_lit("No se pudo bajar ese archivo")) + " (" + (r.error.empty() ? std::to_string(r.status) : r.error) + ")";
    return false;
}

// ---- Renew: pasted GTFS .zip URL / timetable portal (Ovi, 2026-12-29) ----
// The work happens inside the app: no browser is opened as the result.
std::string trim_url(std::string s) {
    const auto b = s.find_first_not_of(" \t\r\n\"'");
    const auto e = s.find_last_not_of(" \t\r\n\"'");
    return b == std::string::npos ? std::string() : s.substr(b, e - b + 1);
}
std::string url_host(const std::string& u) {
    const auto a = u.find("://");
    if (a == std::string::npos) return {};
    const auto b = u.find_first_of("/?#", a + 3);
    return lower(u.substr(a + 3, (b == std::string::npos ? u.size() : b) - a - 3));
}
bool https_url_ok(const std::string& u, std::string& err) {
    if (u.size() > 2048 || u.find_first_of(" \t\r\n<>\"") != std::string::npos) {
        err = "URL non valido: controlla di averlo incollato tutto, senza spazi.";
        return false;
    }
    if (lower(u).rfind("https://", 0) != 0) {
        err = "Serve un URL https:// del portale ufficiale dell'operatore o del comune.";
        return false;
    }
    const std::string host = url_host(u);
    const std::string bare = host.starts_with("[") ? host : host.substr(0, host.find(':'));
    bool local = bare.empty() || bare == "localhost" || bare.ends_with(".local") || bare.find('%') != std::string::npos ||
                 bare == "[::1]" || bare.starts_with("[fe8") || bare.starts_with("[fe9") || bare.starts_with("[fea") ||
                 bare.starts_with("[feb") || bare.starts_with("[fc") || bare.starts_with("[fd") ||
                 bare.find("::ffff:127.") != std::string::npos || bare.find("::ffff:10.") != std::string::npos ||
                 bare.find("::ffff:192.168.") != std::string::npos;
    { // numeric IPv4: private/reserved ranges are not public portals
        int a = -1, b = -1, c = -1, d = -1, used = 0;
        if (omsi::safe_crt::scan(bare.c_str(), "%d.%d.%d.%d%n", &a, &b, &c, &d, &used) == 4 &&
            used == static_cast<int>(bare.size()) && a >= 0 && a <= 255 && b >= 0 && b <= 255 && c >= 0 && c <= 255 && d >= 0 && d <= 255)
            local = local || a == 0 || a == 10 || a == 127 || (a == 100 && b >= 64 && b <= 127) ||
                    (a == 169 && b == 254) || (a == 172 && b >= 16 && b <= 31) || (a == 192 && b == 168) ||
                    (a == 192 && b == 0) || (a == 198 && (b == 18 || b == 19)) || a >= 224;
    }
    if (host.find('@') != std::string::npos || local || (!bare.starts_with("[") && bare.find('.') == std::string::npos)) {
        err = "URL non accettato: niente credenziali nell'indirizzo e niente rete locale, solo portali pubblici https.";
        return false;
    }
    return true;
}
std::string url_path_lower(const std::string& u) {
    return lower(u.substr(0, u.find_first_of("?#")));
}
std::string resolve_url(const std::string& base, std::string href) {
    for (std::size_t p = 0; (p = href.find("&amp;", p)) != std::string::npos;) href.replace(p, 5, "&");
    href = trim_url(href);
    if (href.empty() || href[0] == '#' || lower(href).rfind("javascript:", 0) == 0 || lower(href).rfind("mailto:", 0) == 0) return {};
    if (lower(href).rfind("https://", 0) == 0) return href;
    if (href.find("://") != std::string::npos) return {}; // http/other schemes: never silently rewrite
    if (href.rfind("//", 0) == 0) return "https:" + href;
    const std::string host = url_host(base);
    if (href[0] == '/') return "https://" + host + href;
    std::string dir = base.substr(0, base.find_first_of("?#"));
    const auto slash = dir.rfind('/');
    dir = slash == std::string::npos ? "https://" + host + "/" : dir.substr(0, slash + 1);
    while (href.rfind("../", 0) == 0) { // one folder up, kept simple and inside the same host
        href.erase(0, 3);
        const auto up = dir.rfind('/', dir.size() - 2);
        if (up != std::string::npos && up > 8) dir.erase(up + 1);
    }
    if (href.rfind("./", 0) == 0) href.erase(0, 2);
    return dir + href;
}
std::string strip_tags(std::string s) {
    std::string o;
    bool tag = false;
    for (const char c : s) {
        if (c == '<') tag = true;
        else if (c == '>') tag = false;
        else if (!tag) o += c;
    }
    std::string clean;
    bool space = true;
    for (const char c : o) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            if (!space) clean += ' ';
            space = true;
        } else clean += c, space = false;
    }
    if (clean.size() > 90) clean.resize(90);
    return trim_url(clean);
}
struct HtmlLink {
    std::string url, label;
};
std::vector<HtmlLink> html_links(const std::string& html, const std::string& base) {
    const std::string low = lower(html);
    std::vector<HtmlLink> out;
    std::set<std::string> seen;
    for (std::size_t at = 0; at < low.size();) {
        // href, plus the download-button spellings catalogues use (data-href, data-url, formaction)
        std::size_t found = std::string::npos, attr = 0;
        for (const char* name : {"href", "data-href", "data-url", "formaction"}) {
            const std::size_t k = low.find(name, at);
            if (k != std::string::npos && (found == std::string::npos || k < found)) found = k, attr = std::string(name).size();
        }
        if (found == std::string::npos) break;
        at = found + attr;
        std::size_t q = at;
        while (q < html.size() && (html[q] == ' ' || html[q] == '\t')) ++q;
        if (q >= html.size() || html[q] != '=') continue;
        ++q;
        while (q < html.size() && (html[q] == ' ' || html[q] == '\t')) ++q;
        if (q >= html.size() || (html[q] != '"' && html[q] != '\'')) continue;
        const char quote = html[q++];
        const auto endq = html.find(quote, q);
        if (endq == std::string::npos) continue;
        const std::string url = resolve_url(base, html.substr(q, endq - q));
        std::string err;
        if (url.empty() || !https_url_ok(url, err) || !seen.insert(url).second) continue;
        std::string label;
        const auto gt = html.find('>', endq), lt = gt == std::string::npos ? gt : low.find("</a", gt);
        if (gt != std::string::npos && lt != std::string::npos && lt - gt < 600) label = strip_tags(html.substr(gt + 1, lt - gt - 1));
        if (label.empty()) label = url.substr(url.rfind('/') + 1);
        out.push_back({url, label});
    }
    return out;
}
bool hay_has(const std::string& hay, std::initializer_list<const char*> words) {
    for (const char* w : words)
        if (hay.find(w) != std::string::npos) return true;
    return false;
}
// What a link is, in Ovi's three kinds; "" when it is just a page. Single-stop endpoints
// (Autoguidovie OrariPaline/infoOrari.aspx?p=CODICE) serve a PDF with no .pdf in the address.
std::string resource_kind(const std::string& url, const std::string& label) {
    const std::string path = url_path_lower(url), hay = lower(url + " " + label);
    // Agenzia TPL GTFS files sit on usbshare.agenziatpl.it, KO on 2026-12-29
    // (Ovi: "sito non disponibile / portale usbshare KO", fetch failed here too).
    // Marked, never downloaded or opened in the browser: fallback is CCISS NeTEx
    // (STAR Asset 132349, Autoguidovie 686247, ATM 191301) or ATM GTFS Comune/AMAT.
    if (url_host(url) == "usbshare.agenziatpl.it") return "usbshare_ko";
    // CCISS NAP catalogue download links (the scheda Dataset page's own
    // "ultima risorsa / risorsa validata" buttons): .../download/blob/Asset/<id>/checkedResource
    // or .../resource serves the operator's gz:xml NeTEx with no extension in the address.
    if (hay_has(hay, {"cciss.it/nap/mmtis/public/api/v1/download/blob/asset/"}) &&
        (path.ends_with("/checkedresource") || path.ends_with("/resource")))
        return "netex";
    // NeTEx Italian profile (CCISS NAP): .xml, .xml.gz, or a .gz named netex
    if (path.ends_with(".xml") || path.ends_with(".xml.gz") ||
        (path.ends_with(".gz") && hay_has(hay, {"netex", "cciss", "nap", "dataset"})))
        return "netex";
    if (path.ends_with(".zip")) return "gtfs_zip";
    const bool stop_pdf = hay_has(hay, {"oraripaline", "infoorari", "palina", "paline", "singola fermata", "orari fermata", "stop timetable"});
    if (path.ends_with(".pdf")) return stop_pdf || hay_has(hay, {"fermata"}) ? "pdf_fermata" : "pdf_completi";
    if (stop_pdf && hay_has(hay, {"infoorari", "oraripaline", ".aspx", ".php"})) return "pdf_fermata";
    return {};
}
int resource_score(const PortalResource& r) {
    const std::string hay = lower(r.url + " " + r.label);
    int score = r.kind == "gtfs_zip" ? 300 : r.kind == "netex" ? 280 : r.kind == "pdf_completi" ? 200 : r.kind == "usbshare_ko" ? 10 : 100;
    for (const char* word : {"gtfs", "orari", "orario", "timetable", "trasport", "bus", "linee", "completo", "completi", "palina", "fermata"})
        if (hay.find(word) != std::string::npos) score += 10;
    return score;
}
// Pages worth following inside the operator's own site: orari/linee/fermate/palina and friends.
int page_score(const HtmlLink& l) {
    const std::string path = url_path_lower(l.url), hay = lower(l.url + " " + l.label);
    if (hay_has(path, {".jpg", ".jpeg", ".png", ".gif", ".css", ".js", ".ico", ".svg", ".mp4", ".doc", ".xls", ".ppt"})) return -1;
    if (hay_has(hay, {"login", "logout", "accedi", "registr", "carrello", "checkout", "wp-admin", "privacy", "cookie", "facebook", "instagram", "youtube", "twitter", "linkedin"}))
        return -1;
    int score = 0;
    for (const char* word : {"orari", "orario", "linee", "linea", "fermate", "fermata", "palina", "paline", "timetable", "schedule", "gtfs", "netex", "cciss", "dataset", "open-data", "opendata", "open_data", "download", "trasport", "autobus", "bus"})
        if (hay.find(word) != std::string::npos) score += 10;
    return score;
}
std::string registrable_domain(const std::string& host) {
    std::string bare = host.substr(0, host.find(':'));
    const auto last = bare.rfind('.');
    if (last == std::string::npos || last == 0) return bare;
    const auto prev = bare.rfind('.', last - 1);
    return prev == std::string::npos ? bare : bare.substr(prev + 1);
}
// Bounded same-domain crawl: the pasted site (e.g. Autoguidovie) has no direct PDF on its home
// page, so Feditor follows its orari/linee/fermate/palina pages itself - at most 25 pages,
// depth 2, about 45 seconds, same registrable domain only (subdomains like tools. included).

// Ovi 2026-12-29 (screenshot): the same CCISS NeTEx asset was listed twice,
// once per download spelling (.../Asset/<id>/checkedResource and
// .../Asset/<id>/resource, found again on every crawled catalogue page).
// Dedupe by identity, not by exact URL: CCISS asset id when present, else a
// normalized URL (case, fragment, trailing slash, tracking/session params).
std::string cciss_asset_id(const std::string& url) {
    const std::string low = lower(url);
    const auto a = low.find("/asset/");
    if (a == std::string::npos) return {};
    const auto begin = a + 7;
    const auto end = low.find_first_not_of("0123456789", begin);
    return end == begin ? std::string{} : url.substr(begin, end - begin);
}
const char* cciss_known_operator(const std::string& id) { // assets Ovi verified 2026-12-29
    if (id == "132349") return "STAR Mobility";
    if (id == "686247") return "Autoguidovie";
    if (id == "191301") return "ATM Milano";
    if (id == "2000147") return "AddaBus";
    if (id == "131272") return "NET Trasporti";
    if (id == "132312") return "Brescia Trasporti"; // verified 2026-12-29 audit ATB
    if (id == "131309") return "ATB Bergamo"; // verified 2027-01-01, Dataset 5486
    if (id == "310444") return "SAI Treviglio"; // verified 2027-01-01, urbano Cassano d'Adda
    if (id == "132021") return "STIE"; // verified 2027-01-01, urbano/extraurbano Varese-Milano
    return "";
}
std::string resource_dedupe_key(const std::string& kind, const std::string& url) {
    if (const std::string id = cciss_asset_id(url); !id.empty())
        return kind + ":cciss-asset:" + id; // checkedResource == resource == same operator file
    std::string key = lower(url.substr(0, url.find('#')));
    if (const auto q = key.find('?'); q != std::string::npos) { // drop tracking/session noise, keep real params (palina ?p=)
        std::string kept;
        for (std::size_t at = q + 1; at < key.size();) {
            const auto amp = key.find('&', at);
            const std::string param = key.substr(at, amp == std::string::npos ? amp : amp - at);
            const std::string name = param.substr(0, param.find('='));
            if (name != "_" && !name.starts_with("utm_") && name.find("session") == std::string::npos)
                kept += (kept.empty() ? "?" : "&") + param;
            if (amp == std::string::npos) break;
            at = amp + 1;
        }
        key = key.substr(0, q) + kept;
    }
    while (key.size() > 1 && key.ends_with('/')) key.pop_back();
    return kind + ":" + key;
}
struct PortalScan {
    std::vector<PortalResource> resources;
    int pages = 0;
};
PortalScan scan_portal_site(const std::string& start, const std::string& first_html) {
    PortalScan scan;
    const std::string domain = registrable_domain(url_host(start));
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(45);
    std::set<std::string> seen_pages{start};
    std::map<std::string, std::size_t> seen_resources; // dedupe key -> index in scored
    std::vector<std::pair<int, PortalResource>> scored;
    std::vector<std::pair<std::string, int>> queue{{start, 0}}; // url, depth; first page already read
    std::string html = first_html;
    while (!queue.empty() && scan.pages < 25 && std::chrono::steady_clock::now() < deadline) {
        const auto [url, depth] = queue.front();
        queue.erase(queue.begin());
        if (scan.pages > 0 || url != start) {
            const auto page = http::http_get(widen(url));
            if (page.status != 200 || !page.error.empty() || page.body.size() > (4ull << 20)) continue;
            html.assign(page.body.begin(), page.body.end());
        }
        ++scan.pages;
        std::vector<std::pair<int, HtmlLink>> next;
        for (const auto& link : html_links(html, url)) {
            if (const std::string kind = resource_kind(link.url, link.label); !kind.empty()) {
                const std::string key = resource_dedupe_key(kind, link.url);
                const auto dup = seen_resources.find(key);
                if (dup == seen_resources.end()) {
                    std::string label = link.label;
                    if (kind == "netex") { // CCISS: 50 operators, generic "Download" labels - name operator + asset
                        if (const std::string id = cciss_asset_id(link.url); !id.empty()) {
                            const std::string low_label = lower(label);
                            const bool generic = low_label.empty() || hay_has(low_label, {"download", "risorsa", "resource", "checkedresource"});
                            const char* op = cciss_known_operator(id);
                            if (generic)
                                label = std::string(op[0] ? op : "NeTEx CCISS") + " (Asset " + id + ")";
                            else if (label.find(id) == std::string::npos)
                                label += " (Asset " + id + ")";
                        }
                    }
                    if (kind == "usbshare_ko") label += " (usbshare KO: usa fallback CCISS NeTEx o GTFS ATM Comune/AMAT)";
                    PortalResource r{link.url, label, kind};
                    seen_resources[key] = scored.size();
                    scored.push_back({resource_score(r), std::move(r)});
                } else if (lower(link.url).find("/checkedresource") != std::string::npos &&
                           lower(scored[dup->second].second.url).find("/checkedresource") == std::string::npos) {
                    scored[dup->second].second.url = link.url; // same asset: keep the validated-resource spelling, one row only
                }
                continue;
            }
            if (depth >= 2 || registrable_domain(url_host(link.url)) != domain) continue;
            const int score = page_score(link);
            if (score > 0 && seen_pages.insert(link.url).second) next.push_back({score, link});
        }
        std::sort(next.begin(), next.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        for (auto& [score, link] : next) {
            (void)score;
            if (queue.size() < 40) queue.push_back({link.url, depth + 1});
        }
        html.clear();
    }
    std::sort(scored.begin(), scored.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    for (auto& [score, r] : scored) {
        (void)score;
        scan.resources.push_back(std::move(r));
        if (scan.resources.size() >= 80) break;
    }
    return scan;
}
std::string url_hash(const std::string& u) {
    std::uint64_t h = 1469598103934665603ull;
    for (const unsigned char c : u) h = (h ^ c) * 1099511628211ull;
    char b[24];
    std::snprintf(b, sizeof(b), "%016llx", static_cast<unsigned long long>(h));
    return b;
}
fs::path imported_file(const std::string& url, const fs::path& cache, const char* ext) {
    std::string name = url.substr(0, url.find_first_of("?#"));
    name = name.substr(name.rfind('/') + 1);
    std::string safe;
    for (const char c : name) safe += std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '-' || c == '_' ? c : '_';
    if (safe.size() > 60) safe.resize(60);
    if (safe.empty() || safe[0] == '.') safe = std::string("gtfs") + ext;
    std::error_code ec;
    fs::create_directories(cache / "imported", ec);
    return cache / "imported" / (url_hash(url) + "_" + safe);
}
bool write_file_atomic(const fs::path& file, const char* data, std::size_t n) {
    std::error_code ec;
    if (file.has_parent_path()) fs::create_directories(file.parent_path(), ec);
    fs::path part = file;
    part += ".part";
    {
        std::ofstream f(part, std::ios::binary);
        f.write(data, static_cast<std::streamsize>(n));
        f.flush();
        if (!f) { fs::remove(part, ec); return false; }
    }
    fs::rename(part, file, ec);
    if (ec) {
        std::error_code ec2;
        fs::remove(file, ec2);
        ec.clear();
        fs::rename(part, file, ec);
    }
    return !ec;
}
bool download_limited(const std::string& url, const fs::path& file, std::uint64_t most,
                      const std::shared_ptr<std::atomic<std::uint64_t>>& progress, std::string& err) {
    std::error_code ec;
    const bool have_cache = fs::exists(file, ec) && fs::file_size(file, ec) > 0 && fs::file_size(file, ec) <= most;
    if (have_cache) {
        // Fresh enough: use it. Older than a day: try to refresh (timetables
        // change), but a failed refresh keeps the cached copy instead of
        // leaving Ovi with nothing.
        const auto when = fs::last_write_time(file, ec);
        if (!ec && fs::file_time_type::clock::now() - when < std::chrono::hours(24)) return true;
    }
    fs::path part = file;
    part += ".part";
    // The .part (and http_get_file's .part.part + .meta beside it) is the
    // resume piece of an interrupted download: never delete it here, or a
    // NeTEx cut at 2.1 of 11.6 MB (Autoguidovie CCISS, Ovi 2026-12-30)
    // restarts from zero every time and can be promoted half-way.
    bool too_big = false;
    const auto r = http::http_get_file(widen(url), part, [&](std::uint64_t got, std::uint64_t) {
        if (progress) *progress = got;
        too_big = got > most;
        return !too_big;
    });
    if (too_big) {
        fs::remove(part, ec);
        fs::path nested = part;
        nested += ".part";
        fs::remove(nested, ec);
        nested += ".meta";
        fs::remove(nested, ec);
        if (have_cache) return true; // stale cache beats nothing
        err = "File troppo grande (limite " + std::to_string(most >> 20) + " MB): non scaricato.";
        return false;
    }
    if (r.status != 200 || !r.error.empty() || !fs::exists(part, ec) || fs::file_size(part, ec) == 0 ||
        fs::file_size(part, ec) > most) {
        // .part kept for resume, cache file untouched: an incomplete
        // download is never promoted over a good (or absent) cache copy.
        if (have_cache) return true;
        const auto mb = [](std::uint64_t n) {
            char b[32];
            std::snprintf(b, sizeof(b), "%.1f", static_cast<double>(n) / (1024.0 * 1024.0));
            return std::string(b);
        };
        fs::path nested = part;
        nested += ".part";
        const std::uint64_t held = fs::exists(nested, ec) ? fs::file_size(nested, ec) : 0;
        err = "Download interrotto o troncato dal portale";
        if (r.content_length > 0)
            err += ": ricevuti " + mb(held) + " MB su " + mb(r.content_length) + " MB";
        else if (held > 0)
            err += ": ricevuti " + mb(held) + " MB, poi la connessione si e' chiusa";
        err += " (HTTP " + std::to_string(r.status) +
               (r.error.empty() ? std::string() : ", " + r.error) +
               "). Non ho messo il file incompleto in cache: il pezzo .part resta e al prossimo tentativo "
               "Feditor riprende da li'. Se il browser lo scarica completo, puoi anche scegliere quel file "
               "dal computer (File GTFS (.zip) o NeTEx (.xml/.xml.gz), import locale).";
        return false;
    }
    fs::rename(part, file, ec);
    if (ec) {
        std::error_code ec2;
        fs::remove(file, ec2);
        ec.clear();
        fs::rename(part, file, ec);
    }
    if (ec) {
        err = "Non riesco a salvare il file nella cache di Feditor.";
        return false;
    }
    return true;
}
std::string gtfs_date(const std::string& ymd) {
    return ymd.size() == 8 ? ymd.substr(6, 2) + "/" + ymd.substr(4, 2) + "/" + ymd.substr(0, 4) : ymd;
}
bool validate_gtfs_zip(GtfsUrlPreview& out) {
    Zip z(out.file);
    if (!z.ok) {
        out.error = "Il file scaricato non è uno zip leggibile: forse il portale chiede login o ha dato una pagina HTML.";
        return false;
    }
    std::string missing;
    for (const char* need : {"routes.txt", "stops.txt", "trips.txt", "stop_times.txt"})
        if (z.find(need) < 0) missing += std::string(missing.empty() ? "" : ", ") + need;
    if (!missing.empty()) {
        out.error = "Zip scaricato, ma non è un GTFS completo: mancano " + missing + ".";
        return false;
    }
    z.table("agency.txt", {"agency_name"}, [&](const std::vector<std::string>& v) {
        if (out.agency.empty()) out.agency = v[0];
        return out.agency.empty();
    });
    z.table("routes.txt", {"route_short_name", "route_long_name"}, [&](const std::vector<std::string>& v) {
        ++out.routes;
        const std::string name = v[0].empty() ? v[1] : v[0] + (v[1].empty() ? "" : " - " + v[1]);
        if (!name.empty() && out.sample_routes.size() < 12) out.sample_routes.push_back(name);
        return true;
    });
    z.table("stops.txt", {"stop_id"}, [&](const std::vector<std::string>&) { ++out.stops; return true; });
    z.table("trips.txt", {"trip_id"}, [&](const std::vector<std::string>&) { ++out.trips; return true; });
    std::string from, to;
    z.table("feed_info.txt", {"feed_start_date", "feed_end_date"}, [&](const std::vector<std::string>& v) {
        from = v[0], to = v[1];
        return false;
    });
    if (from.empty())
        z.table("calendar.txt", {"start_date", "end_date"}, [&](const std::vector<std::string>& v) {
            if (!v[0].empty() && (from.empty() || v[0] < from)) from = v[0];
            if (!v[1].empty() && v[1] > to) to = v[1];
            return true;
        });
    out.period = from.empty() ? "periodo non dichiarato nel feed" : gtfs_date(from) + " - " + gtfs_date(to);
    if (out.agency.empty()) out.agency = "azienda non dichiarata nel feed";
    if (out.routes == 0 || out.stops == 0 || out.trips == 0) {
        out.error = "GTFS vuoto o illeggibile (linee/fermate/corse a zero): non importato.";
        return false;
    }
    return true;
}
bool preview_netex_downloaded(GtfsUrlPreview& out, const fs::path& netex_file, const fs::path& cache) {
    const fs::path gtfs = cache / "imported" / (url_hash(out.source_url) + "_netex_gtfs.zip");
    const NetexPreview got = convert_netex_file(netex_file, gtfs);
    out.error = got.error;
    if (!got.error.empty()) return false;
    out.file = got.gtfs_zip;
    out.agency = got.agency;
    out.period = got.period;
    out.sample_routes = got.sample_routes;
    out.operators = got.operators;
    out.routes = got.routes;
    out.stops = got.stops;
    out.trips = got.trips;
    out.notes = got.notes;
    out.is_netex = true;
    return true;
}

// Ovi, 2026-12-29: importing a timetable PDF means reading it inside Feditor,
// not opening the browser. Best-effort text extraction from the PDF content
// streams (FlateDecode via miniz, Tj/TJ strings), then a sidecar .txt/.json
// with the text, the times and the line codes found. Honest limit: a PDF is
// not GTFS, so no routes are invented - the sidecar is what gets imported.
std::string pdf_inflate(const std::string& data) {
    for (const int window : {MZ_DEFAULT_WINDOW_BITS, -MZ_DEFAULT_WINDOW_BITS}) {
        mz_stream zs{};
        if (mz_inflateInit2(&zs, window) != MZ_OK) continue;
        zs.next_in = reinterpret_cast<const unsigned char*>(data.data());
        zs.avail_in = static_cast<unsigned int>(data.size());
        std::string out;
        char buf[65536];
        int status = MZ_OK;
        while (status == MZ_OK && out.size() < (64ull << 20)) {
            zs.next_out = reinterpret_cast<unsigned char*>(buf);
            zs.avail_out = sizeof(buf);
            status = mz_inflate(&zs, MZ_NO_FLUSH);
            out.append(buf, sizeof(buf) - zs.avail_out);
            if (zs.avail_out != 0 && status == MZ_OK) break;
        }
        mz_inflateEnd(&zs);
        if ((status == MZ_STREAM_END || status == MZ_OK) && !out.empty()) return out;
    }
    return {};
}
std::string pdf_unescape(const std::string& in) {
    std::string out;
    for (std::size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '\\' && i + 1 < in.size()) {
            const char c = in[++i];
            if (c >= '0' && c <= '7') { // octal escape \\340 = a-grave in WinAnsi PDFs
                int v = c - '0';
                for (int k = 0; k < 2 && i + 1 < in.size() && in[i + 1] >= '0' && in[i + 1] <= '7'; ++k)
                    v = v * 8 + (in[++i] - '0');
                out += static_cast<char>(v);
            } else out += c == 'n' ? '\n' : c == 'r' ? ' ' : c == 't' ? ' ' : c;
        } else out += in[i];
    }
    return out;
}
// WinAnsi bytes >= 0xA0 are Latin-1 letters (a-grave, e-acute...):
// re-encode as UTF-8 so stop names and validity words stay readable.
std::string pdf_winansi_utf8(const std::string& in) {
    std::string out;
    for (const unsigned char c : in) {
        if (c < 0x80) out += static_cast<char>(c);
        else if (c >= 0xA0) { out += static_cast<char>(0xC0 | (c >> 6)); out += static_cast<char>(0x80 | (c & 0x3F)); }
        else out += ' ';
    }
    return out;
}
std::string pdf_extract_text(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    const std::string raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::string text;
    std::size_t pos = 0;
    while (true) {
        std::size_t begin = raw.find("\nstream", pos); if (begin != std::string::npos) ++begin;
        if (begin == std::string::npos) break;
        std::size_t start = begin + 6;
        if (start < raw.size() && raw[start] == '\r') ++start;
        if (start < raw.size() && raw[start] == '\n') ++start;
        const std::size_t end = raw.find("endstream", start);
        if (end == std::string::npos) break;
        pos = end + 9;
        std::string chunk = raw.substr(start, end - start);
        while (!chunk.empty() && (chunk.back() == '\n' || chunk.back() == '\r')) chunk.pop_back();
        std::string content = pdf_inflate(chunk);
        if (content.empty() && chunk.find("Tj") != std::string::npos) content = chunk; // uncompressed stream
        // literal strings (...) and hex strings <...> shown by Tj / TJ.
        // Renew fix (Ovi: PDF orari non caricati): many timetable PDFs write
        // text as hex <30353A3535> or split digits in TJ arrays; literal-only
        // extraction found no times at all. Hex is decoded (UTF-16BE with BOM,
        // else single-byte), fragments joined without a space when they look
        // like pieces of a time/number, so 05 . 55 stays readable.
        for (std::size_t i = 0; i < content.size(); ++i) {
            if (content[i] == '<' && i + 1 < content.size() && content[i + 1] != '<') {
                const std::size_t close = content.find('>', i);
                if (close == std::string::npos || close - i > 8192) continue;
                std::string hex;
                for (std::size_t k = i + 1; k < close; ++k)
                    if (std::isxdigit(static_cast<unsigned char>(content[k]))) hex += content[k];
                if (hex.size() < 2) continue;
                if (hex.size() % 2) hex += '0';
                std::string bytes;
                for (std::size_t k = 0; k + 1 < hex.size(); k += 2)
                    bytes += static_cast<char>(std::stoi(hex.substr(k, 2), nullptr, 16));
                std::string clean;
                if (bytes.size() >= 2 && static_cast<unsigned char>(bytes[0]) == 0xFE &&
                    static_cast<unsigned char>(bytes[1]) == 0xFF) {
                    for (std::size_t k = 2; k + 1 < bytes.size(); k += 2)
                        if (bytes[k] == 0) clean += bytes[k + 1];
                } else if (bytes.size() >= 4 && bytes.size() % 2 == 0 &&
                           std::count_if(bytes.begin(), bytes.end(), [](char b) { return b == 0; }) >=
                               static_cast<long>(bytes.size() / 2 - 1)) {
                    for (std::size_t k = 0; k + 1 < bytes.size(); k += 2)
                        if (bytes[k] == 0) clean += bytes[k + 1];
                } else clean = bytes;
                if (!clean.empty()) { text += pdf_winansi_utf8(clean); text += ' '; }
                i = close;
                if (text.size() > (8ull << 20)) return text;
                continue;
            }
            if ((content[i] == 'T' && i + 1 < content.size() &&
                 (content[i + 1] == 'd' || content[i + 1] == 'D' || content[i + 1] == '*')) ||
                content[i] == '\'') { text += '\n'; ++i; continue; }
            if (content[i] != '(') continue;
            std::string lit;
            int depth = 1;
            for (++i; i < content.size() && depth > 0; ++i) {
                if (content[i] == '\\' && i + 1 < content.size()) { lit += content[i]; lit += content[++i]; }
                else if (content[i] == '(') { ++depth; lit += content[i]; }
                else if (content[i] == ')') { if (--depth > 0) lit += content[i]; }
                else lit += content[i];
            }
            --i;
            const std::string clean = pdf_unescape(lit);
            if (!clean.empty()) { text += pdf_winansi_utf8(clean); text += ' '; }
            if (text.size() > (8ull << 20)) return text;
        }
        text += '\n';
    }
    return text;
}
bool pdf_preview_fill(GtfsUrlPreview& out, const std::string& kind) {
    std::ifstream in(out.file, std::ios::binary);
    char magic[4]{};
    in.read(magic, 4);
    if (std::memcmp(magic, "%PDF", 4) != 0) {
        out.error = "Il file scaricato non è un PDF vero: forse il portale chiede login.";
        return false;
    }
    out.is_pdf = true;
    out.agency = out.file.filename().string();
    const std::string text = pdf_extract_text(out.file);
    // times HH:MM and line codes (z509, 965, M2...) found in the text
    std::vector<std::string> times, codes;
    std::set<std::string> seen_times, seen_codes;
    for (std::size_t i = 0; i + 4 < text.size(); ++i) {
        if (std::isdigit(static_cast<unsigned char>(text[i])) && std::isdigit(static_cast<unsigned char>(text[i + 1])) &&
            (text[i + 2] == ':' || text[i + 2] == '.') && std::isdigit(static_cast<unsigned char>(text[i + 3])) &&
            std::isdigit(static_cast<unsigned char>(text[i + 4]))) {
            const int hh = (text[i] - '0') * 10 + (text[i + 1] - '0');
            const int mm = (text[i + 3] - '0') * 10 + (text[i + 4] - '0');
            const bool bounded = (i == 0 || !std::isdigit(static_cast<unsigned char>(text[i - 1]))) &&
                                 (i + 5 >= text.size() || !std::isdigit(static_cast<unsigned char>(text[i + 5])));
            std::string t = text.substr(i, 5); t[2] = ':'; // Italian PDFs: 05.55 = 05:55
            if (bounded && hh <= 29 && mm <= 59 && seen_times.insert(t).second) times.push_back(t);
            i += 4;
        }
    }
    std::istringstream words(text);
    for (std::string w; words >> w;) {
        while (!w.empty() && std::ispunct(static_cast<unsigned char>(w.front()))) w.erase(w.begin());
        while (!w.empty() && std::ispunct(static_cast<unsigned char>(w.back()))) w.pop_back();
        const bool has_digit = std::any_of(w.begin(), w.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); });
        const bool has_alpha = std::any_of(w.begin(), w.end(), [](char c) { return std::isalpha(static_cast<unsigned char>(c)); });
        // numeric-only line codes too (175, 176, 965): has_alpha excluded them
        if (w.size() >= 2 && w.size() <= 6 && has_digit && (has_alpha || w.size() >= 3) && seen_codes.insert(w).second) codes.push_back(w);
        if (codes.size() >= 40) break;
    }
    out.routes = static_cast<int>(codes.size());
    out.trips = static_cast<int>(times.size());
    // Printed period + operator + timetable rows (historic or modern
    // PDF alike): the period printed in the PDF decides which years
    // it proves. Filename/snapshot date alone proves nothing.
    const auto facts = omsi::pdf_tt::parse(text);
    out.pdf_operator = facts.operator_name;
    if (!facts.operator_name.empty()) out.agency = facts.operator_name;
    out.pdf_printed_period = facts.period.found ? facts.period.raw : "";
    out.pdf_period_from_year = facts.period.found ? facts.period.from.y : 0;
    out.pdf_period_to_year = facts.period.found ? facts.period.to.y : 0;
    out.pdf_period_anomaly = facts.period.anomaly;
    out.pdf_rows.clear();
    for (const auto& r : facts.rows) {
        std::string row = r.text;
        for (const auto& t : r.times) row += (row.empty() ? "" : " ") + t;
        out.pdf_rows.push_back(row);
    }
    out.period = facts.period.found
        ? ("Periodo stampato nel PDF: " + facts.period.raw +
           (facts.period.anomaly ? " (anomalia come stampata)" : ""))
        : (kind == "pdf_fermata" ? "PDF orari singola fermata (periodo stampato non trovato: giallo, non prova un anno)"
                                 : "PDF orari completi (periodo stampato non trovato: giallo, non prova un anno)");
    // sample lines: text fragments around the first times, for the preview
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line) && out.sample_routes.size() < 12;) {
        while (!line.empty() && std::isspace(static_cast<unsigned char>(line.front()))) line.erase(line.begin());
        if (line.size() > 3) out.sample_routes.push_back(line.substr(0, 140));
    }
    if (out.sample_routes.empty() && !codes.empty())
        out.sample_routes.push_back("Codici linea trovati: " + codes.front());
    // Preview only: keep the payload, write the sidecar on import OK.
    out.pdf_kind = kind;
    out.pdf_text = text;
    out.pdf_codes = codes;
    out.pdf_times = times;
    out.pdf_imported = false;
    out.notes = text.empty()
        ? "PDF scaricato in cache, ma testo non estraibile (forse scansione/immagine): sidecar vuoto, nessuna linea inventata."
        : "Testo PDF estratto dentro Feditor: " + std::to_string(codes.size()) + " codici linea, " +
              std::to_string(times.size()) + " orari HH:MM, " + std::to_string(out.pdf_rows.size()) +
              " righe orari. " + out.period +
              ". Premi Importa per salvare il sidecar .txt/.json in cache (un PDF non diventa GTFS da solo).";
    return true;
}

std::string json_escape(const std::string& s) {
    std::string o;
    for (const unsigned char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += static_cast<char>(c); }
        else if (c == '\n') o += "\\n";
        else if (c == '\r') o += "\\r";
        else if (c == '\t') o += "\\t";
        else if (c < 0x20) { char b[8]; std::snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
        else o += static_cast<char>(c);
    }
    return o;
}
bool write_pdf_sidecar(GtfsUrlPreview& out, std::string& err) {
    if (!out.is_pdf || out.file.empty()) { err = "Nessun PDF in anteprima da importare."; return false; }
    fs::path txt = out.file; txt += ".txt";
    fs::path json = out.file; json += ".json";
    const std::string body = "Fonte: " + out.source_url + "\nTipo: " + out.period + "\n\n" + out.pdf_text;
    std::string js = "{\"source_url\":\"" + json_escape(out.source_url) + "\",\"kind\":\"" + json_escape(out.pdf_kind) +
        "\",\"operator\":\"" + json_escape(out.pdf_operator) + "\",\"printed_period\":\"" +
        json_escape(out.pdf_printed_period) + "\",\"period_from_year\":" + std::to_string(out.pdf_period_from_year) +
        ",\"period_to_year\":" + std::to_string(out.pdf_period_to_year) +
        ",\"period_anomaly\":" + (out.pdf_period_anomaly ? "true" : "false") +
        ",\"rule\":\"green only printed period covering chosen year; no period yellow; wrong period red, never relabelled\",\"rows\":[";
    for (std::size_t i = 0; i < out.pdf_rows.size(); ++i) js += (i ? "," : "") + std::string("\"") + json_escape(out.pdf_rows[i]) + "\"";
    js += "],\"line_codes\":[";
    for (std::size_t i = 0; i < out.pdf_codes.size(); ++i) js += (i ? "," : "") + std::string("\"") + json_escape(out.pdf_codes[i]) + "\"";
    js += "],\"times\":[";
    for (std::size_t i = 0; i < out.pdf_times.size() && i < 500; ++i) js += (i ? "," : "") + std::string("\"") + json_escape(out.pdf_times[i]) + "\"";
    js += "]}\n";
    if (!write_file_atomic(txt, body.data(), body.size()) || !write_file_atomic(json, js.data(), js.size())) {
        err = "Non riesco a salvare il sidecar PDF nella cache di Feditor.";
        return false;
    }
    out.pdf_imported = true;
    return true;
}
bool preview_downloaded(GtfsUrlPreview& out, const std::string& url, const fs::path& cache,
                        const std::shared_ptr<std::atomic<std::uint64_t>>& progress) {
    const std::string kind = resource_kind(url, "");
    if (kind == "netex") {
        const fs::path file = imported_file(url, cache, url_path_lower(url).ends_with(".gz") ? ".xml.gz" : ".xml");
        for (int attempt = 0; attempt < 2; ++attempt) {
            if (!download_limited(url, file, 400ull << 20, progress, out.error)) return false;
            std::error_code ec;
            out.bytes = fs::file_size(file, ec);
            if (preview_netex_downloaded(out, file, cache)) return true;
            const bool truncated = out.error.find(".gz") != std::string::npos ||
                                   out.error.find("troncato") != std::string::npos ||
                                   out.error.find("corrotto") != std::string::npos;
            if (!truncated || attempt == 1) break;
            // A truncated copy promoted by an older build sits in cache
            // "fresh" for a day and would fail forever (2.1 MB instead of
            // the browser's complete 11.6 MB, Autoguidovie 2026-12-30):
            // drop that cache copy and download again, resuming the .part.
            fs::remove(file, ec);
        }
        char mb[32];
        std::snprintf(mb, sizeof(mb), "%.1f", static_cast<double>(out.bytes) / (1024.0 * 1024.0));
        out.error += " (file in cache: " + std::string(mb) +
                     " MB). Se il browser ha scaricato il file completo, scegli quello dal computer: "
                     "File GTFS (.zip) o NeTEx (.xml/.xml.gz), import locale, senza riscaricare.";
        return false;
    }
    const bool pdf = kind == "pdf_completi" || kind == "pdf_fermata";
    out.file = imported_file(url, cache, pdf ? ".pdf" : ".zip");
    out.is_pdf = pdf;
    if (!download_limited(url, out.file, (pdf ? 50ull : 400ull) << 20, progress, out.error)) return false;
    std::error_code ec;
    out.bytes = fs::file_size(out.file, ec);
    if (pdf) return pdf_preview_fill(out, kind);
    return validate_gtfs_zip(out);
}


} // namespace

std::vector<Feed> find_feeds(const std::string& city, const fs::path& cache, std::string& err) {
    const auto hits = find_cities(city, err);
    return hits.empty() ? std::vector<Feed>{} : find_feeds(hits[0], cache, err);
}

std::vector<Feed> find_feeds(const CityHit& city, const fs::path& cache, std::string& err, bool gone) {
    std::vector<Feed> out;
    err.clear();
    const double la = city.lat, lo = city.lon;
    const std::string& cc = city.cc;
    const std::string t = catalogue_text(cache);
    if (t.empty()) {
        err = tr_lit("No se pudo bajar el catálogo de transporte (sin conexión?)");
        return out;
    }
    const char *p = t.data(), *e = p + t.size();
    const auto head = csv_row(p, e);
    auto col = [&](const char* n) {
        const auto it = std::find(head.begin(), head.end(), n);
        return static_cast<std::size_t>(it - head.begin());
    };
    const std::size_t c_id = col("id"), c_type = col("data_type"), c_cc = col("location.country_code"), c_sub = col("location.subdivision_name"),
                      c_mun = col("location.municipality"), c_prov = col("provider"), c_name = col("name"), c_direct = col("urls.direct_download"),
                      c_auth = col("urls.authentication_type"), c_latest = col("urls.latest"), c_lic = col("urls.license"),
                      c_s = col("location.bounding_box.minimum_latitude"), c_n = col("location.bounding_box.maximum_latitude"),
                      c_w = col("location.bounding_box.minimum_longitude"), c_e = col("location.bounding_box.maximum_longitude"), c_st = col("status");
    while (p < e) {
        const auto r = csv_row(p, e);
        auto at = [&](std::size_t i) { return i < r.size() ? r[i] : std::string(); };
        if (at(c_type) != "gtfs" || (at(c_st) == "deprecated") != gone || at(c_s).empty()) continue;
        const double s = std::strtod(at(c_s).c_str(), nullptr), n = std::strtod(at(c_n).c_str(), nullptr), w = std::strtod(at(c_w).c_str(), nullptr),
                     o = std::strtod(at(c_e).c_str(), nullptr);
        if (la < s - 0.09 || la > n + 0.09 || lo < w - 0.12 || lo > o + 0.12) continue; // (or ends some 10 km short of its middle: the next region's, that comes in)
        // (another country's: a stray stop at 0, 0 makes a small town's box span half the world)
        if (!cc.empty() && !at(c_cc).empty() && at(c_cc) != cc) continue;
        if (at(c_cc).empty() && (n - s) * (o - w) > 60.0) continue;
        Feed f;
        f.id = at(c_id);
        f.provider = at(c_prov) + (at(c_name).empty() ? "" : " (" + at(c_name) + ")");
        for (const auto i : {c_mun, c_sub})
            if (!at(i).empty() && f.place != at(i)) f.place += (f.place.empty() ? "" : ", ") + at(i);
        if (const auto& where = city.country.empty() ? at(c_cc) : city.country; !where.empty()) f.place += (f.place.empty() ? "" : ", ") + where;
        const auto auth = at(c_auth);
        f.url = !at(c_latest).empty() ? at(c_latest) : auth.empty() || auth == "0" ? at(c_direct) : std::string();
        f.license = at(c_lic);
        f.old = at(c_st) == "inactive";
        f.area = (n - s) * (o - w);
        if (!f.url.empty()) out.push_back(std::move(f));
    }
    for (const auto& o : kOwn) {
        if (gone || la < o.s || la > o.n || lo < o.w || lo > o.e || (!cc.empty() && cc != o.cc)) continue;
        Feed f;
        f.id = o.id, f.provider = o.provider, f.url = o.url, f.page = o.page, f.license = o.license;
        f.place = std::string(o.place) + ", " + (city.country.empty() ? o.cc : city.country);
        f.area = (o.n - o.s) * (o.e - o.w);
        out.push_back(std::move(f));
    }
    std::sort(out.begin(), out.end(), [](const Feed& a, const Feed& b) { return std::tie(a.area, a.id) < std::tie(b.area, b.id); });
    if (out.size() > 80) out.resize(80);
    if (out.empty()) err = tr_lit("Ninguna empresa de esa ciudad publica sus recorridos (GTFS). Si tenés su archivo .zip, usalo en Más opciones, Archivo GTFS");
    return out;
}

fs::path download_feed(const Feed& f, const fs::path& cache, std::string& err, std::atomic<std::uint64_t>& progress, const std::atomic<bool>& stop) {
    std::error_code ec;
    fs::create_directories(cache, ec);
    const fs::path file = feed_file(f, cache);
    return fs::exists(file, ec) || fetch_feed(f, file, err, progress, stop) ? file : fs::path{};
}

GtfsUrlPreview preview_gtfs_url(const std::string& pasted, const fs::path& cache,
                                const std::shared_ptr<std::atomic<std::uint64_t>>& progress) {
    GtfsUrlPreview out;
    const std::string url = trim_url(pasted);
    out.source_url = url;
    if (!https_url_ok(url, out.error)) return out;
    if (resource_kind(url, "") == "usbshare_ko") { // Agenzia TPL file host down: say so, point at the fallback, download nothing
        out.error = "Portale usbshare Agenzia TPL KO/non disponibile (verificato 29/12/2026): non scarico niente da li'. "
                    "Fallback dentro Feditor: CCISS NeTEx STAR Mobility (Asset 132349), Autoguidovie (Asset 686247), ATM (Asset 191301), "
                    "oppure GTFS ATM Milano Comune di Milano ds929 / AMAT.";
        return out;
    }
    if (!resource_kind(url, "").empty()) { // direct gtfs.zip, NeTEx, complete PDF or single-stop PDF/endpoint
        preview_downloaded(out, url, cache, progress);
        return out;
    }
    // A portal page (operator / comune): read it here, list its GTFS/PDF links here.
    const auto page = http::http_get(widen(url));
    if (page.status != 200 || !page.error.empty()) {
        out.error = "Portale non raggiungibile" + (page.error.empty() ? " (HTTP " + std::to_string(page.status) + ")." : ": " + page.error);
        return out;
    }
    if (page.body.size() > (10ull << 20)) {
        out.error = "Pagina del portale troppo grande da leggere (oltre 10 MB).";
        return out;
    }
    const bool zip_body = page.body.size() > 4 && page.body[0] == 'P' && page.body[1] == 'K';
    const bool pdf_body = page.body.size() > 4 && std::memcmp(page.body.data(), "%PDF", 4) == 0;
    if (zip_body || pdf_body) { // the portal URL itself serves the file (no .zip/.pdf in the address)
        out.file = imported_file(url, cache, pdf_body ? ".pdf" : ".zip");
        out.is_pdf = pdf_body;
        if (!write_file_atomic(out.file, reinterpret_cast<const char*>(page.body.data()), page.body.size())) {
            out.error = "Non riesco a salvare il file del portale nella cache di Feditor.";
            return out;
        }
        out.bytes = page.body.size();
        if (pdf_body) pdf_preview_fill(out, "pdf_completi");
        else validate_gtfs_zip(out);
        return out;
    }
    const bool gz_body = page.body.size() > 2 && static_cast<unsigned char>(page.body[0]) == 0x1f &&
                         static_cast<unsigned char>(page.body[1]) == 0x8b;
    const std::string head(page.body.begin(), page.body.begin() + (std::min<std::size_t>)(page.body.size(), 4096));
    const bool xml_body = head.find("PublicationDelivery") != std::string::npos ||
                          (head.find("<?xml") != std::string::npos && lower(head).find("netex") != std::string::npos);
    if (gz_body || xml_body) { // the URL itself serves NeTEx (CCISS-style, no .xml in the address)
        const fs::path file = imported_file(url, cache, gz_body ? ".xml.gz" : ".xml");
        if (!write_file_atomic(file, reinterpret_cast<const char*>(page.body.data()), page.body.size())) {
            out.error = "Non riesco a salvare il NeTEx del portale nella cache di Feditor.";
            return out;
        }
        out.bytes = page.body.size();
        preview_netex_downloaded(out, file, cache);
        return out;
    }
    // No direct file on this page: understand the site - bounded same-domain crawl of its
    // orari/linee/fermate/palina pages (Autoguidovie-style), classifying what turns up.
    const auto scan = scan_portal_site(url, std::string(page.body.begin(), page.body.end()));
    out.resources = scan.resources;
    out.pages_scanned = scan.pages;
    if (std::any_of(out.resources.begin(), out.resources.end(), [](const PortalResource& r) { return r.kind == "usbshare_ko"; }))
        out.notes = "I file GTFS Agenzia TPL stanno su usbshare.agenziatpl.it, KO/non disponibile (verificato 29/12/2026): "
                    "sono segnati [usbshare KO] in fondo alla lista. Fallback dentro Feditor: CCISS NeTEx STAR (Asset 132349), "
                    "Autoguidovie (Asset 686247), ATM (Asset 191301), oppure GTFS ATM Milano Comune ds929 / AMAT.";
    if (out.resources.empty())
        out.error = "Ho letto " + std::to_string(scan.pages) +
                    " pagine del sito (orari/linee/fermate) e non ho trovato gtfs.zip, NeTEx (.xml/.xml.gz) né PDF orari completi o di singola fermata. "
                    "Forse gli orari sono solo in una app o dietro login: prova a incollare il link diretto al gtfs.zip o al PDF.";
    return out;
}

GtfsUrlPreview preview_netex_path(const fs::path& input, const fs::path& cache) {
    GtfsUrlPreview out;
    out.source_url = input.string();
    std::error_code ec;
    fs::create_directories(cache / "imported", ec);
    out.bytes = fs::file_size(input, ec);
    const fs::path gtfs = cache / "imported" / (url_hash(input.string()) + "_netex_gtfs.zip");
    const NetexPreview got = convert_netex_file(input, gtfs);
    out.error = got.error;
    if (!got.error.empty()) { // local import: say which copy was picked, complete or truncated
        char mb[32];
        std::snprintf(mb, sizeof(mb), "%.1f", static_cast<double>(out.bytes) / (1024.0 * 1024.0));
        out.error += " (file locale scelto: " + std::string(mb) +
                     " MB; se e' la copia troncata, scegli quella completa scaricata dal browser)";
    }
    if (got.error.empty()) {
        out.file = got.gtfs_zip;
        out.agency = got.agency;
        out.period = got.period;
        out.sample_routes = got.sample_routes;
        out.operators = got.operators;
        out.routes = got.routes;
        out.stops = got.stops;
        out.trips = got.trips;
        out.notes = got.notes;
        out.is_netex = true;
    }
    return out;
}

void search_everywhere(const CityHit& city, const std::string& line, const fs::path& cache, const std::shared_ptr<Sweep>& s,
                       const std::vector<LineVariant>* want) {
    // (the agencies' own files alone: OpenStreetMap's bus lines are old or drawn by halves)
    const auto add = [line, city](Sweep& w, std::vector<LineVariant> v) {
        std::lock_guard<std::mutex> lk(w.mu);
        std::set<std::string> had; // (a second file with the same line of the same company adds nothing)
        const auto key = [](const LineVariant& l) { return ref_key(l.ref) + "|" + no_accents(l.op); };
        for (const auto& l : w.lines)
            if (!l.gtfs_zip.empty()) had.insert(key(l));
        if (ref_key(line).empty()) { // (the whole city: the same line in the file of the town and in the region's, under another name)
            std::set<std::string> twice;
            const std::string town = no_accents(city.name.substr(0, city.name.find(',')));
            // ("P.Za D'Azeglio Nord" and "Viareggio P.Za D'Azeglio" are one place: a word of its own in both)
            const auto same = [&](const std::string& a, const std::string& b) {
                static const std::set<std::string> plain{"capolinea", "piazza", "piazzale", "stazione", "terminal", "viale", "avenida", "estacion", "station", "strasse", "plaza"};
                if (a.empty() || b.empty()) return false;
                if (no_accents(a) == no_accents(b)) return true;
                const auto x = tokens(a), y = tokens(b);
                return std::any_of(x.begin(), x.end(), [&](const std::string& t) {
                    return t.size() >= 4 && !is_digit(t[0]) && t != town && !plain.count(t) && std::find(y.begin(), y.end(), t) != y.end();
                });
            };
            for (const auto& l : v)
                if (!l.gtfs_zip.empty() && std::any_of(w.lines.begin(), w.lines.end(), [&](const LineVariant& o) {
                        return !o.gtfs_zip.empty() && o.gtfs_zip != l.gtfs_zip && ref_key(o.ref) == ref_key(l.ref) &&
                               ((same(l.from, o.from) && same(l.to, o.to)) || (same(l.from, o.to) && same(l.to, o.from)));
                    }))
                    twice.insert(ref_key(l.ref));
            std::erase_if(v, [&](const LineVariant& l) { return !l.gtfs_zip.empty() && twice.count(ref_key(l.ref)); });
        }
        for (auto& l : v)
            if (l.gtfs_zip.empty() || !had.count(key(l))) w.lines.push_back(std::move(l));
        std::set<std::string> official;
        int top = 9;
        for (const auto& l : w.lines) {
            if (!l.gtfs_zip.empty()) official.insert(base_of(ref_key(l.ref))); // (the 84A is a branch of the 84)
            if (!ref_key(line).empty()) top = (std::min)(top, line_rank(l, line));
        }
        std::erase_if(w.lines, [&](const LineVariant& l) { return (l.gtfs_zip.empty() && official.count(base_of(ref_key(l.ref)))) || (top < 3 && line_rank(l, line) >= 3); });
        ++w.done;
        ++w.version;
    };
    {
        std::lock_guard<std::mutex> lk(s->mu);
        s->total = 0;
    }
    std::string e;
    auto feeds = find_feeds(city, cache, e);
    std::stable_partition(feeds.begin(), feeds.end(), [](const Feed& f) { return !f.old; }); // (an old one may be all there is of a line)
    if (feeds.size() > 12) feeds.resize(12); // (from the city's own to the country's)
    {
        std::lock_guard<std::mutex> lk(s->mu);
        s->total += static_cast<int>(feeds.size());
        if (feeds.empty()) s->error = e;
        ++s->version;
    }
    std::atomic<std::size_t> next{0};
    std::vector<std::thread> crew;
    for (int k = 0; k < 3; ++k)
        crew.emplace_back([&] {
            for (std::size_t i; !s->stop && (i = next++) < feeds.size();) {
                const auto& f = feeds[i];
                {
                    std::lock_guard<std::mutex> lk(s->mu);
                    s->now = f.provider;
                }
                std::string err;
                std::atomic<std::uint64_t> got{0};
                const auto zip = download_feed(f, cache, err, got, s->stop);
                s->bytes += got.load();
                add(*s, zip.empty() || s->stop ? std::vector<LineVariant>{} : search_gtfs(zip, line, &city, err));
                if (want) {
                    std::lock_guard<std::mutex> lk(s->mu);
                    if (official_of(s->lines, *want).size() >= want->size()) s->stop = true;
                }
            }
        });
    for (auto& t : crew) t.join();
}

// ---- a line's number alone: every one in the world ----

const std::vector<std::string>& country_codes() {
    static const std::vector<std::string> v = [] {
        std::istringstream in(
            "AD AE AF AG AI AL AM AO AR AS AT AU AW AX AZ BA BB BD BE BF BG BH BI BJ BL BM BN BO BQ BR BS BT BW BY BZ CA CC CD CF CG CH CI CK CL CM "
            "CN CO CR CU CV CW CX CY CZ DE DJ DK DM DO DZ EC EE EG ER ES ET FI FJ FK FM FO FR GA GB GD GE GF GG GH GI GL GM GN GP GQ GR GT GU GW GY "
            "HK HN HR HT HU ID IE IL IM IN IQ IR IS IT JE JM JO JP KE KG KH KI KM KN KP KR KW KY KZ LA LB LC LI LK LR LS LT LU LV LY MA MC MD ME MF "
            "MG MH MK ML MM MN MO MP MQ MR MS MT MU MV MW MX MY MZ NA NC NE NF NG NI NL NO NP NR NU NZ OM PA PE PF PG PH PK PL PM PR PS PT PW PY QA "
            "RE RO RS RU RW SA SB SC SD SE SG SH SI SK SL SM SN SO SR SS ST SV SX SY SZ TC TD TG TH TJ TK TL TM TN TO TR TT TV TW TZ UA UG US UY UZ "
            "VA VC VE VG VI VN VU WF WS XK YE YT ZA ZM ZW");
        return std::vector<std::string>(std::istream_iterator<std::string>(in), {});
    }();
    return v;
}

std::string country_name(const std::string& cc) {
    if (cc.size() != 2) return cc;
    // (Windows' own names, in any language)
    using Fn = int (*)(const char*, const char*, char16_t*, int, int*);
    static const Fn name_of = [] {
        for (const wchar_t* dll : {L"icu.dll", L"icuuc.dll"})
            if (const HMODULE m = LoadLibraryExW(dll, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32))
                if (const auto f = GetProcAddress(m, "uloc_getDisplayCountry")) return reinterpret_cast<Fn>(reinterpret_cast<void*>(f));
        return Fn{};
    }();
    static std::mutex mu;
    static std::map<std::string, std::string> known;
    const std::string lang = ui::i18n::language_code();
    std::lock_guard<std::mutex> lk(mu);
    const auto [it, fresh] = known.try_emplace(lang + cc, cc);
    if (!fresh) return it->second;
    char16_t w[128]{};
    int n = 0, bad = 0;
    if (name_of) n = name_of(("und_" + cc).c_str(), lang.c_str(), w, 127, &bad);
    if (bad > 0 || n <= 0 || n > 127) {
        const std::string of = "und-" + cc;
        n = GetLocaleInfoEx(std::wstring(of.begin(), of.end()).c_str(), LOCALE_SENGLISHCOUNTRYNAME, reinterpret_cast<wchar_t*>(w), 127) - 1;
    }
    if (n <= 0) return it->second;
    char b[400];
    const int k = WideCharToMultiByte(CP_UTF8, 0, reinterpret_cast<const wchar_t*>(w), n, b, sizeof(b), nullptr, nullptr);
    if (k > 0) it->second.assign(b, static_cast<std::size_t>(k));
    return it->second;
}

namespace {

// Where a line is, by squares of ~10 km: the town and the country of each, kept on disk for good.
struct Spot {
    std::string cc, town;
};
struct Square {
    std::string key;
    double lat = 0, lon = 0;
};
std::mutex g_spots_mu;
std::map<std::string, Spot> g_spots;
std::string g_spots_of; // the file they were read from

std::string square_of(double lat, double lon) {
    char b[32];
    std::snprintf(b, sizeof(b), "%d,%d", static_cast<int>(std::floor(lat / 0.1)), static_cast<int>(std::floor(lon / 0.15)));
    return b;
}
fs::path spots_file() {
    std::lock_guard<std::mutex> lk(g_answers_mu);
    return g_answers.empty() ? fs::path{} : g_answers / (std::string("lugares_") + ui::i18n::language_code() + ".tsv");
}
void read_spots() { // (g_spots_mu held)
    const auto file = spots_file();
    const auto name = path_utf8(file) + "|" + ui::i18n::language_code();
    if (name == g_spots_of) return;
    g_spots_of = name;
    g_spots.clear();
    std::ifstream in(file, std::ios::binary);
    for (std::string l; std::getline(in, l);) {
        const auto a = l.find('\t'), b = a == std::string::npos ? a : l.find('\t', a + 1);
        if (b != std::string::npos) g_spots[l.substr(0, a)] = {l.substr(a + 1, b - a - 1), l.substr(b + 1)};
    }
}
bool spot_at(const std::string& key, Spot& out) {
    std::lock_guard<std::mutex> lk(g_spots_mu);
    read_spots();
    const auto it = g_spots.find(key);
    if (it == g_spots.end()) return false;
    out = it->second;
    return true;
}

// Each element of an Overpass answer, in its order.
struct Element {
    std::string type;
    std::int64_t id = 0;
    double lat = 0, lon = 0;
    std::map<std::string, std::string> tags;
};
template <class F> bool each_element(const std::string& text, F&& f) {
    Reader r{text.data(), text.data() + text.size()};
    r.object([&](const std::string& key) {
        if (key != "elements") return r.skip();
        r.array([&] {
            Element m;
            r.object([&](const std::string& k) {
                if (k == "type") m.type = r.str();
                else if (k == "id") m.id = r.inum();
                else if (k == "center") r.object([&](const std::string& c) { (c == "lat" ? m.lat : m.lon) = r.num(); });
                else if (k == "tags") r.object([&](const std::string& t) { m.tags[t] = r.str(); });
                else r.skip();
            });
            if (!r.bad) f(m);
        });
    });
    return !r.bad;
}

// One request for the town and the country of up to 60 squares.
bool ask_spots(const std::vector<Square>& v) {
    const std::string lang = ui::i18n::language_code();
    std::string q = "[out:json][timeout:60];";
    for (std::size_t i = 0; i < v.size(); ++i) {
        char at[64], n[24];
        std::snprintf(at, sizeof(at), "%.4f,%.4f", v[i].lat, v[i].lon);
        std::snprintf(n, sizeof(n), "%d", static_cast<int>(i));
        q += std::string("is_in(") + at + ");area._[\"ISO3166-1\"][\"admin_level\"=\"2\"]->.c;make p i=" + n + ",cc=c.u(t[\"ISO3166-1\"]);out;node(around:12000," + at +
             ")[place~\"^(city|town)$\"];convert t k=t[\"place\"],n=t[\"name\"],e=t[\"name:en\"],l=t[\"name:" + lang + "\"],p=t[\"population\"],y=lat(),x=lon();out;";
    }
    std::string err;
    const auto t = overpass(q, err, nullptr, 2);
    if (t.empty()) return false;
    std::vector<Spot> got(v.size());
    std::vector<double> best(v.size(), 0.0);
    std::size_t i = v.size();
    const bool good = each_element(t, [&](Element& m) {
        if (m.type == "p") {
            i = static_cast<std::size_t>(std::atoi(m.tags["i"].c_str()));
            if (i < v.size() && m.tags["cc"].size() == 2) got[i].cc = m.tags["cc"];
        } else if (m.type == "t" && i < v.size()) { // the town that says most: large, and not far
            const double km = metres(v[i].lat, v[i].lon, std::atof(m.tags["y"].c_str()), std::atof(m.tags["x"].c_str())) / 1000.0;
            double people = std::atof(m.tags["p"].c_str());
            if (people < 1000) people = m.tags["k"] == "city" ? 150000 : 12000;
            const double w = people / (1.0 + km * km / 25.0);
            if (w <= best[i]) return;
            std::string n = m.tags["l"].empty() ? m.tags["n"] : m.tags["l"];
            // (in letters the editor's font has: its English name for one in Arabic or Thai)
            if (m.tags["l"].empty() && !m.tags["e"].empty() && std::any_of(n.begin(), n.end(), [](char c) { return static_cast<unsigned char>(c) >= 0xCA; })) n = m.tags["e"];
            for (char& c : n)
                if (static_cast<unsigned char>(c) < 32) c = ' ';
            if (!n.empty()) best[i] = w, got[i].town = n;
        }
    });
    if (!good) return false;
    std::lock_guard<std::mutex> lk(g_spots_mu);
    read_spots();
    const auto file = spots_file();
    std::ofstream out;
    if (!file.empty()) {
        std::error_code ec;
        fs::create_directories(file.parent_path(), ec);
        out.open(file, std::ios::binary | std::ios::app);
    }
    for (std::size_t k = 0; k < v.size(); ++k) {
        g_spots[v[k].key] = got[k];
        if (!got[k].cc.empty()) out << v[k].key << '\t' << got[k].cc << '\t' << got[k].town << '\n';
    }
    return true;
}

void place_line(LineVariant& l, const Spot& p) {
    if (!p.cc.empty()) l.cc = p.cc;
    l.place = p.town;
    if (!l.cc.empty()) l.place += (l.place.empty() ? "" : ", ") + country_name(l.cc);
}

// Its words that say which place it is ("Estación Retiro" -> retiro).
std::set<std::string> own_words(const std::string& text, const std::string& town) {
    static const std::set<std::string> plain{"capolinea", "piazza", "piazzale", "stazione", "terminal", "viale", "avenida", "estacion", "station", "strasse",
                                             "plaza", "street", "road", "place", "gare", "bahnhof", "hauptbahnhof", "busbahnhof", "transport", "transports",
                                             "transporte", "transportes", "verkehrs", "verkehrsverbund", "city", "public", "company"};
    std::set<std::string> o;
    const auto t = tokens(town);
    for (auto& w : tokens(text))
        if (w.size() >= 4 && !is_digit(w[0]) && !plain.count(w) && std::find(t.begin(), t.end(), w) == t.end()) o.insert(std::move(w));
    return o;
}
} // namespace

void search_world(const std::string& line, const std::string& cc, const std::shared_ptr<Sweep>& s) {
    const auto say = [&](const std::string& e) {
        std::lock_guard<std::mutex> lk(s->mu);
        s->error = e;
        ++s->version;
    };
    // the number as it may be written ("8a": 8a, 8A)
    std::set<std::string> refs;
    std::string typed = line;
    while (!typed.empty() && typed.back() == ' ') typed.pop_back();
    while (!typed.empty() && typed.front() == ' ') typed.erase(0, 1);
    for (std::string r : {typed, ref_key(typed)}) {
        std::erase_if(r, [](char c) { return c == '"' || c == '\\' || static_cast<unsigned char>(c) < 32; });
        if (r.empty()) continue;
        refs.insert(r);
        refs.insert(lower(r));
        for (char& c : r) c = static_cast<char>(static_cast<unsigned char>(c) < 0x80 ? std::toupper(static_cast<unsigned char>(c)) : c);
        refs.insert(r);
    }
    if (refs.empty()) return say(tr_lit("Poné el número de la línea"));
    const std::string want = ref_key(typed), base = base_of(want), kind = "relation[type=route][route~\"^(bus|trolleybus|minibus)$\"]";
    std::string q = "[out:json][timeout:60];";
    if (cc.empty()) {
        q += "(";
        for (const auto& r : refs) q += kind + "[\"ref\"=\"" + r + "\"];";
    } else { // (one country has few: "118" is "118BA" there, and a line may have nothing but a name)
        q += "area[\"ISO3166-1\"=\"" + cc + "\"][\"admin_level\"=\"2\"]->.a;(";
        std::string re;
        if (want.empty()) return say(tr_lit("Poné el número de la línea"));
        if (is_digit(base[0])) re = "(^|[^0-9])" + base + "([^0-9]|$)";
        else
            for (const auto& w : tokens(typed)) {
                re += re.empty() ? "" : ".*";
                for (const char c : w) re += std::strchr("aeioun", c) ? std::string(".{1,2}") : std::string(1, c); // (with its accent or without)
            }
        for (const char* k : {"ref", "name", "operator"})
            if (!is_digit(base[0]) || *k != 'o') q += kind + "[" + k + "~\"" + re + "\",i](area.a);";
    }
    q += ");out tags center;";
    {
        std::lock_guard<std::mutex> lk(s->mu);
        s->total = 1;
        s->now = "OpenStreetMap";
    }
    std::string err, t = kept_answer(q, 7);
    if (t.empty()) {
        t = overpass(q, err, nullptr, 2);
        if (!t.empty()) keep_answer(q, t);
        else t = kept_answer(q, 3650);
    }
    if (t.empty()) return say(err.empty() ? std::string(tr_lit("Los servidores de OpenStreetMap no responden")) : err);
    std::vector<LineVariant> all;
    std::map<std::string, Square> squares;
    std::set<std::string> had; // (the same way drawn twice)
    const bool good = each_element(t, [&](Element& m) {
        if (m.type != "relation") return;
        ORelation r;
        r.id = m.id;
        for (const auto& [k, v] : m.tags) r.tags.emplace_back(k, v);
        auto v = variant_of(r);
        if (!cc.empty() && is_digit(base[0]) && rank_of(v.ref.empty() ? v.name.substr(0, v.name.find(':')) : v.ref, v.name, base) > 1) return; // (a street's number in its name)
        v.stops = 0; // (its members were not asked for)
        v.lat = m.lat, v.lon = m.lon, v.cc = cc;
        const auto key = square_of(m.lat, m.lon);
        if (!had.insert(no_accents(key + "|" + v.ref + "|" + v.op + "|" + v.from + "|" + v.to + "|" + v.name)).second) return;
        squares.try_emplace(key, Square{key, m.lat, m.lon});
        all.push_back(std::move(v));
    });
    if (!good) return say(tr_lit("Respuesta ilegible de OpenStreetMap"));
    if (all.empty()) {
        {
            std::lock_guard<std::mutex> lk(s->mu);
            s->done = 1;
        }
        return say(tr_lit("Ninguna línea con ese número: probá con la ciudad"));
    }
    std::sort(all.begin(), all.end(), [](const LineVariant& a, const LineVariant& b) {
        return std::tie(a.op, a.network, a.name, a.osm_id) < std::tie(b.op, b.network, b.name, b.osm_id);
    });
    std::vector<Square> ask;
    for (const auto& [k, q1] : squares)
        if (Spot p; !spot_at(k, p)) ask.push_back(q1);
    // A number every town has ("1") has thousands of squares: some of them all over the world, and the rest take the
    // country of the nearest one known.
    constexpr std::size_t kEach = 60, kMost = 600;
    if (ask.size() > kMost) {
        std::vector<Square> some;
        for (std::size_t i = 0; i < kMost; ++i) some.push_back(ask[i * ask.size() / kMost]);
        ask = std::move(some);
    }
    const auto place_all = [&](bool guess) {
        std::vector<std::tuple<double, double, Spot>> known;
        if (guess)
            for (const auto& [k, sq] : squares)
                if (Spot p; spot_at(k, p) && !p.cc.empty()) known.emplace_back(sq.lat, sq.lon, p);
        std::map<std::string, Spot> now;
        for (const auto& [k, sq] : squares) {
            Spot p;
            if (!spot_at(k, p) && guess) {
                double best = 150000;
                for (const auto& [la, lo, o] : known)
                    if (std::abs(la - sq.lat) < 1.5)
                        if (const double d = metres(la, lo, sq.lat, sq.lon); d < best) best = d, p.cc = o.cc;
            }
            now[k] = p;
        }
        for (auto& l : all) place_line(l, now[square_of(l.lat, l.lon)]);
        std::lock_guard<std::mutex> lk(s->mu);
        s->lines = all;
        ++s->version;
    };
    {
        std::lock_guard<std::mutex> lk(s->mu);
        s->done = 1;
        s->total = 1 + static_cast<int>((ask.size() + kEach - 1) / kEach);
        s->now = ask.empty() ? "" : tr_lit("ciudad y país de cada una");
    }
    place_all(false);
    for (std::size_t i = 0; i < ask.size() && !s->stop; i += kEach) {
        const std::vector<Square> some(ask.begin() + static_cast<std::ptrdiff_t>(i), ask.begin() + static_cast<std::ptrdiff_t>((std::min)(ask.size(), i + kEach)));
        if (!ask_spots(some)) break; // (busy servers: the lines are there all the same)
        place_all(false);
        std::lock_guard<std::mutex> lk(s->mu);
        ++s->done;
    }
    place_all(true);
}

std::vector<LineVariant> official_of(const std::vector<LineVariant>& found, const std::vector<LineVariant>& osm) {
    std::vector<LineVariant> out;
    if (osm.empty()) return out;
    std::vector<const LineVariant*> cand;
    std::set<std::string> firms;
    for (const auto& l : found)
        if (!l.gtfs_zip.empty() && line_rank(l, osm[0].ref) <= 1) cand.push_back(&l), firms.insert(no_accents(l.op));
    const std::string town = osm[0].place;
    const auto share = [&](const std::string& a, const std::string& b) {
        const auto x = own_words(a, town), y = own_words(b, town);
        return std::any_of(x.begin(), x.end(), [&](const std::string& w) { return y.count(w) > 0; });
    };
    std::set<const LineVariant*> used;
    for (const auto& o : osm) {
        const LineVariant* best = nullptr;
        int top = 0;
        for (const auto* l : cand) {
            if (used.count(l)) continue;
            const int ends = share(o.from, l->from) + share(o.to, l->to), back = share(o.from, l->to) + share(o.to, l->from);
            const bool firm = share(o.op + " " + o.network, l->op + " " + l->network);
            if (!(ends == 2 || (ends == 1 && back <= 1 && (firm || firms.size() == 1)))) continue;
            const int score = ends * 4 + firm * 2 + (line_rank(*l, o.ref) == 0);
            if (score > top) top = score, best = l;
        }
        if (best) used.insert(best), out.push_back(*best);
    }
    if (!out.empty()) return out;
    // (stops under other names: the only company with that number there, or the same company)
    for (const auto* l : cand) {
        const bool firm = share(osm[0].op + " " + osm[0].network, l->op + " " + l->network);
        if (!firm && (firms.size() > 1 || osm[0].lat == 0 || metres(l->lat, l->lon, osm[0].lat, osm[0].lon) > 25000)) continue;
        out.push_back(*l);
        for (const auto* b : cand)
            if (b != l && b->op == l->op && !l->from.empty() && no_accents(b->from) == no_accents(l->to) && no_accents(b->to) == no_accents(l->from)) {
                out.push_back(*b);
                break;
            }
        break;
    }
    return out;
}

LineVariant line_of_link(const std::string& link, std::string& err) {
    auto v = search_lines(link, "", err);
    if (!v.empty() && v[0].lat == 0 && v[0].lon == 0) // (a line's relation of relations: one of its ways)
        if (auto w = search_lines("relation/" + std::to_string(v[0].osm_id), "", err); !w.empty()) v = std::move(w);
    if (v.empty()) return {};
    auto& l = v[0];
    if (l.lat != 0 || l.lon != 0) {
        const Square q{square_of(l.lat, l.lon), l.lat, l.lon};
        Spot p;
        if (!spot_at(q.key, p) && ask_spots({q})) (void)spot_at(q.key, p);
        place_line(l, p);
    }
    return l;
}

std::vector<LineVariant> find_official(std::vector<LineVariant> osm, const fs::path& cache, const std::shared_ptr<Sweep>& s) {
    if (osm.empty() || (osm[0].lat == 0 && osm[0].lon == 0)) return {};
    if (osm[0].cc.empty()) { // (not reached by the search yet)
        const Square q{square_of(osm[0].lat, osm[0].lon), osm[0].lat, osm[0].lon};
        Spot p;
        if (!spot_at(q.key, p) && ask_spots({q})) (void)spot_at(q.key, p);
        for (auto& o : osm) place_line(o, p);
    }
    CityHit c;
    c.name = osm[0].place;
    c.cc = osm[0].cc;
    c.country = country_name(c.cc);
    c.lat = osm[0].lat, c.lon = osm[0].lon;
    c.s = c.lat - 0.2, c.n = c.lat + 0.2, c.w = c.lon - 0.28, c.e = c.lon + 0.28;
    search_everywhere(c, osm[0].ref, cache, s, &osm);
    std::lock_guard<std::mutex> lk(s->mu);
    return official_of(s->lines, osm);
}

GtfsUrlPreview preview_pdf_path(const fs::path& input, const fs::path& cache) {
    GtfsUrlPreview out;
    out.source_url = input.string();
    std::error_code ec;
    fs::create_directories(cache / "imported", ec);
    out.file = cache / "imported" / (url_hash(input.string()) + "_" + input.filename().string());
    fs::copy_file(input, out.file, fs::copy_options::overwrite_existing, ec);
    if (ec) { out.error = "Non riesco a copiare il PDF in cache."; return out; }
    out.bytes = fs::file_size(out.file, ec);
    pdf_preview_fill(out, "pdf_completi");
    return out;
}

bool import_pdf_sidecar(GtfsUrlPreview& preview, std::string& err) {
    err.clear();
    return write_pdf_sidecar(preview, err);
}

std::vector<LineVariant> search_gtfs(const fs::path& zip, const std::string& line, std::string& err) { return search_gtfs(zip, line, nullptr, err); }

// What an agency's file leaves out of a numbered line: ATC of La Spezia has the way back of its A as a route with no number,
// "Aulla". A way without its return takes it from such a route, where that one goes from its end to its beginning by the
// same stops. And a line that comes back to where it began is told by the place it goes to, not by the terminal it left.
static void complete_ways(Zip& z, const fs::path& zip, std::vector<LineVariant>& out) {
    if (out.empty() || out.size() > 40 || z.size_of("stop_times.txt") > (300ull << 20)) return;
    std::set<std::string> bare, buses;
    z.table("routes.txt", {"route_id", "route_short_name", "route_long_name", "route_type"}, [&](const auto& r) {
        if (!bus_type(trimmed(r[3]))) return true;
        buses.insert(r[0]);
        if (trimmed(r[1]).empty()) bare.insert(r[0]);
        return true;
    });
    struct Run {
        std::string head;
        int n = 1;
        std::vector<std::pair<int, std::string>> stops;
    };
    std::map<std::string, Run> runs; // by trip
    for (const auto& v : out) runs[v.gtfs_shape];
    std::map<std::string, std::string> first_of; // a way of a route without a number -> the trip looked at
    z.table("trips.txt", {"route_id", "trip_id", "trip_headsign", "direction_id", "shape_id"}, [&](const auto& r) {
        if (!bare.count(r[0]) || r[4].empty()) return true;
        const auto [i, fresh] = first_of.try_emplace(r[0] + "\n" + r[3] + "\n" + r[4], r[1]);
        if (fresh) runs[r[1]].head = r[2];
        else ++runs[i->second].n;
        return true;
    });
    z.table("stop_times.txt", {"trip_id", "stop_id", "stop_sequence"}, [&](const auto& r) {
        if (const auto i = runs.find(r[0]); i != runs.end()) i->second.stops.emplace_back(std::atoi(r[2].c_str()), r[1]);
        return true;
    });
    std::map<std::string, GtfsStop> stops;
    z.table("stops.txt", {"stop_id", "stop_name", "stop_lat", "stop_lon"}, [&](const auto& r) {
        double la = std::strtod(r[2].c_str(), nullptr), lo = std::strtod(r[3].c_str(), nullptr);
        if (!std::isfinite(la) || la < -90 || la > 90) la = 0;   // NaN coordinates poison preview sorting/tiles
        if (!std::isfinite(lo) || lo < -180 || lo > 180) lo = 0;
        stops[r[0]] = {r[1], la, lo};
        return true;
    });
    std::map<std::string, std::vector<const GtfsStop*>> way;
    for (auto& [t, r] : runs) {
        std::sort(r.stops.begin(), r.stops.end());
        auto& w = way[t];
        for (const auto& [q, id] : r.stops)
            if (const auto i = stops.find(id); i != stops.end()) w.push_back(&i->second);
    }
    const auto apart = [](const GtfsStop* a, const GtfsStop* b) { return metres(a->lat, a->lon, b->lat, b->lon); };
    const auto along = [&](const std::vector<const GtfsStop*>& a, const std::vector<const GtfsStop*>& b) { // how many of a's stops b has too (0..1)
        std::size_t n = 0;
        for (const auto* s : a) n += std::any_of(b.begin(), b.end(), [&](const GtfsStop* o) { return apart(s, o) < 250; });
        return a.empty() ? 0.0 : static_cast<double>(n) / static_cast<double>(a.size());
    };
    const std::size_t had = out.size();
    for (std::size_t i = 0; i < had; ++i) {
        const auto w = way[out[i].gtfs_shape];
        if (w.size() < 4 || out[i].ref.empty()) continue;
        if (apart(w.front(), w.back()) < 350) {
            double away = 0;
            for (const auto* s : w) away = (std::max)(away, apart(w.front(), s));
            if (away < 800) continue;
            std::size_t best = 0;
            for (std::size_t k = 0; k < w.size(); ++k)
                if (apart(w.front(), w[k]) > away * 0.85 && (!best || std::fabs(k - w.size() * 0.5) < std::fabs(best - w.size() * 0.5))) best = k;
            std::string name = w[best]->name;
            while (!name.empty() && (name.back() == '.' || name.back() == ' ')) name.pop_back();
            out[i].turn = out[i].to = name;
            out[i].name = out[i].ref + " -> " + name + " (" + tr_lit("circular") + ")";
            continue;
        }
        const bool back = std::any_of(out.begin(), out.end(), [&](const LineVariant& o) {
            const auto& q = way[o.gtfs_shape];
            return o.ref == out[i].ref && o.op == out[i].op && q.size() > 1 && apart(q.front(), w.back()) < 900 && apart(q.back(), w.front()) < 900;
        });
        if (back) continue;
        const std::string* pick = nullptr;
        double most = 0;
        for (const auto& [key, t] : first_of) {
            const auto& q = way[t];
            if (q.size() < 4 || apart(q.front(), w.back()) > 700 || apart(q.back(), w.front()) > 700) continue;
            const double a = along(q, w), b = along(w, q);
            if (a < 0.75 || b < 0.65) continue;
            if (const double c = a + b + 0.02 * (std::min)(runs[t].n, 20); c > most) most = c, pick = &t;
        }
        if (!pick) continue;
        const auto& q = way[*pick];
        LineVariant v = out[i];
        v.gtfs_shape = *pick, v.gtfs_zip = zip;
        v.from = q.front()->name, v.to = q.back()->name;
        v.name = v.ref + " -> " + (runs[*pick].head.empty() ? v.to : runs[*pick].head);
        v.lat = q.front()->lat, v.lon = q.front()->lon;
        v.stops = static_cast<int>(q.size()), v.part = 0;
        log::info("gtfs: the way back of " + out[i].name + " is in a route without a number: " + v.name);
        out.push_back(std::move(v));
    }
}

std::vector<LineVariant> search_gtfs(const fs::path& zip, const std::string& line, const CityHit* near_, std::string& err, const IndexLine* of) {
    std::vector<LineVariant> out;
    err.clear();
    Zip z(zip);
    if (!z.ok) {
        err = tr_lit("No se pudo abrir el archivo GTFS (.zip)");
        return out;
    }
    struct Route {
        std::string shorty, longy, agency;
        int rank = 9;
    };
    std::map<std::string, Route> routes;
    const std::string want = ref_key(line);
    int top = 9;
    std::map<std::string, std::string> agency; // (one alone may go without an id)
    z.table("agency.txt", {"agency_id", "agency_name"}, [&](const auto& r) {
        agency[trimmed(r[0])] = r[1];
        return true;
    });
    const auto firm_of = [&](const std::string& id) {
        const auto a = agency.find(trimmed(id)); // (as the index has them)
        return a != agency.end() ? a->second : agency.size() == 1 ? agency.begin()->second : std::string();
    };
    bool by_sign = false; // the line asked for is known by its signs alone
    const bool has = z.table("routes.txt", {"route_id", "route_short_name", "route_long_name", "route_type", "agency_id", "route_desc"}, [&](const auto& r) {
        if (!bus_type(trimmed(r[3]))) return true;
        if (of) { // (a name taken from its signs is not in this table)
            const auto [ref, name] = route_name(number_of_route(r[1], r[0], r[2]), r[2], r[5]);
            // Renew (Ovi 2026-12-29, linea 175 in NeTEx): exact route_id wins;
            // otherwise normalized ref/agency/name (accents, case, spacing and
            // punctuation in a converted NeTEx file must not lose the line).
            const bool same_id = !of->route_id.empty() && trimmed(r[0]) == trimmed(of->route_id) &&
                                 (of->agency_id.empty() || trimmed(r[4]).empty() || trimmed(r[4]) == trimmed(of->agency_id));
            if (!same_id) {
                const auto norm = [](const std::string& s) { return ref_key(short_text(s)); };
                const std::string nref = norm(ref), nwant = norm(of->ref);
                // Pavia: short name may carry a company prefix ("AGI175") or the
                // index ref may carry it instead; the number tail must match.
                const bool ref_ok = nref == nwant ||
                    (nref.size() > nwant.size() && nref.compare(nref.size() - nwant.size(), std::string::npos, nwant) == 0) ||
                    (nwant.size() > nref.size() && nwant.compare(nwant.size() - nref.size(), std::string::npos, nref) == 0);
                if (!ref_ok) return true;
                if (!of->op.empty() && norm(firm_of(r[4])) != norm(of->op) &&
                    (of->agency_id.empty() || trimmed(r[4]) != trimmed(of->agency_id))) return true;
                if (!of->name.empty() && says_where(name) && norm(name) != norm(of->name)) return true;
            }
            by_sign = by_sign || (!of->name.empty() && !says_where(name));
        }
        const std::string no = number_of_route(r[1], r[0], r[2]);
        int k = want.empty() ? 0 : rank_of(no.empty() ? r[2] : no, no + " " + r[2] + " " + r[5], want); // (no line: all of them)
        // (by a word of its name too: some agencies give half their lines no number)
        if (k > 3 && want.size() >= 4 && !std::any_of(want.begin(), want.end(), [](char c) { return is_digit(c); }) && ref_key(r[2] + " " + r[5]).find(want) != std::string::npos) k = 2;
        if (k > 3) return true;
        top = (std::min)(top, k);
        const bool code = r[2].find(' ') == std::string::npos && !r[5].empty(); // ("JNAMBA084": its name is in the description)
        routes[r[0]] = {no, code ? r[5] : r[2], r[4], k};
        return true;
    });
    if (!has) {
        err = tr_lit("Ese .zip no es un GTFS (falta routes.txt)");
        return out;
    }
    if (top < 3) std::erase_if(routes, [](const auto& r) { return r.second.rank == 3; });
    if (routes.empty()) {
        err = tr_lit("Ese GTFS no tiene esa línea");
        return out;
    }
    if (by_sign && routes.size() > 1) { // (of the lines of that number, the ones with a sign that is in its name)
        std::set<std::string> ours;
        z.table("trips.txt", {"route_id", "trip_headsign"}, [&](const auto& r) {
            const std::string h = short_text(r[1]);
            if (h.empty() || !routes.count(r[0]) || ours.count(r[0])) return true;
            const std::string &n = of->name;
            if (n == h || n.rfind(h + " - ", 0) == 0 || (n.size() > h.size() + 3 && n.compare(n.size() - h.size() - 3, std::string::npos, " - " + h) == 0)) ours.insert(r[0]);
            return true;
        });
        if (!ours.empty()) std::erase_if(routes, [&](const auto& r) { return !ours.count(r.first); });
    }
    // one trip per route and direction: its most used shape
    struct Pick {
        std::string trip, head, shape;
        int n = 0;
        double size = 0; // stops or metres, where it was looked at
    };
    const bool few = !want.empty() || of; // (not the whole city's)
    std::map<std::tuple<std::string, std::string, std::string>, Pick> picks;
    std::unordered_map<std::string, std::pair<std::string, std::string>> bare; // trips with no shape -> route, direction
    std::unordered_map<std::string, std::string> heads;
    z.table("trips.txt", {"route_id", "trip_id", "trip_headsign", "direction_id", "shape_id"}, [&](const auto& r) {
        if (!routes.count(r[0])) return true;
        if (few && r[4].empty()) { // (no direction and no sign either: told apart by their ends)
            bare[r[1]] = {r[0], r[3]}, heads[r[1]] = r[2];
            return true;
        }
        auto& p = picks[{r[0], r[3], r[4].empty() ? r[2] : r[4]}];
        if (p.n++ == 0) p.trip = r[1], p.head = r[2], p.shape = r[4];
        return true;
    });
    // where each one starts and ends: its shape's ends (a city's stop_times.txt has over a gigabyte; its shapes a few MB)
    struct Way {
        std::vector<std::tuple<int, double, double>> pts;
        std::string first, last; // stop ids
        int lo = INT_MAX, hi = INT_MIN, stops = 0;
    };
    std::map<std::string, Way> shapes, trips;
    using Key = std::pair<std::string, std::string>;
    std::map<Key, std::vector<const Pick*>> by_key; // route, direction -> its ways, the most used first
    for (const auto& [k, p] : picks) by_key[{std::get<0>(k), std::get<1>(k)}].push_back(&p);
    // Of the ones run often enough the most used, unless another one goes a good deal further: a line whose buses mostly turn
    // back half way is still the whole line.
    const auto usual = [](std::vector<const Pick*>& v) {
        std::stable_sort(v.begin(), v.end(), [](const Pick* a, const Pick* b) { return a->n > b->n; });
        const Pick* b = v.front();
        for (const Pick* p : v)
            if (p->n * 4 >= v.front()->n && p->size > b->size * 1.25) b = p;
        return b;
    };
    std::map<std::tuple<std::string, std::string, std::string>, const Pick*> best; // route, direction, and one more word where they have none
    std::map<const Pick*, int> part_of;   // LineVariant::part, where it is not 0
    std::map<std::string, Pick> patterns; // the trips with no shape, by their stops
    if (!bare.empty()) {
        struct Run {
            const Key* key = nullptr;
            std::uint64_t sum = 0;
            std::string first, last;
            int lo = INT_MAX, hi = INT_MIN, stops = 0;
        };
        std::unordered_map<std::string, Run> runs;
        std::string id;
        Run* on = nullptr;
        z.lines("stop_times.txt", {"trip_id", "stop_id", "stop_sequence"}, [&](const std::string_view* f) {
            if (f[0] != id) {
                id = f[0];
                const auto b = bare.find(id);
                on = b == bare.end() ? nullptr : &runs[id];
                if (on) on->key = &b->second;
            }
            if (!on) return true;
            const int q = std::atoi(std::string(f[2]).c_str());
            on->sum += (std::hash<std::string_view>{}(f[1]) ^ (static_cast<std::uint64_t>(q) * 0x9E3779B97F4A7C15ull)) * 0xD6E8FEB86659FD93ull;
            if (q < on->lo) on->lo = q, on->first = f[1];
            if (q > on->hi) on->hi = q, on->last = f[1];
            ++on->stops;
            return true;
        });
        std::map<Key, std::vector<const Pick*>> of_key;
        for (const auto& [t, r] : runs) {
            if (r.stops < 2) continue;
            auto& p = patterns[r.key->first + "\n" + r.key->second + "\n" + std::to_string(r.sum)];
            // (the same one of them every time: its departures are kept under it)
            if (p.n++ == 0 || t < p.trip) p.trip = t, p.head = heads[t], p.size = r.stops;
        }
        for (const auto& [k, p] : patterns) of_key[bare[p.trip]].push_back(&p);
        for (auto& [k, v] : of_key) {
            const bool named = !k.second.empty() || std::any_of(v.begin(), v.end(), [](const Pick* p) { return !p->head.empty(); });
            if (!k.second.empty()) {
                best[{k.first, k.second, std::string()}] = usual(v);
            } else if (named) {
                std::map<std::string, std::vector<const Pick*>> by_head;
                for (const Pick* p : v) by_head[p->head].push_back(p);
                for (auto& [head, w] : by_head) best[{k.first, k.second, head}] = usual(w);
            } else { // there and back look alike: every way that is not a part of a longer one
                std::stable_sort(v.begin(), v.end(), [](const Pick* a, const Pick* b) { return a->size != b->size ? a->size > b->size : a->n > b->n; });
                int most = 0;
                for (const Pick* p : v) most = (std::max)(most, p->n);
                std::vector<const Pick*> kept;
                for (const Pick* p : v) {
                    const auto& r = runs[p->trip];
                    const bool part = std::any_of(kept.begin(), kept.end(), [&](const Pick* o) { return runs[o->trip].first == r.first || runs[o->trip].last == r.last; });
                    if (part || p->n * 4 < most || kept.size() >= 6) continue;
                    kept.push_back(p);
                    best[{k.first, k.second, r.first + "|" + r.last}] = p;
                }
            }
        }
        for (const auto& [k, p] : best) {
            const auto& r = runs[p->trip];
            auto& w = trips[p->trip];
            w.first = r.first, w.last = r.last, w.stops = r.stops;
        }
    }
    for (auto& [k, v] : by_key) {
        std::stable_sort(v.begin(), v.end(), [](const Pick* a, const Pick* b) { return a->n > b->n; });
        const bool all = of && !k.second.empty(); // (one line's own list: the ways it seldom goes as well)
        for (std::size_t i = 0; i < v.size() && i < (!few ? 1u : k.second.empty() ? 8u : all ? 16u : 4u); ++i)
            if (!v[i]->shape.empty() && (all || v[i]->n * 4 >= v[0]->n)) shapes[v[i]->shape];
    }
    if (!shapes.empty())
        z.table("shapes.txt", {"shape_id", "shape_pt_lat", "shape_pt_lon", "shape_pt_sequence"}, [&](const auto& r) {
            if (const auto i = shapes.find(r[0]); i != shapes.end())
                i->second.pts.emplace_back(std::atoi(r[3].c_str()), shape_point(r[1], r[2]).first, shape_point(r[1], r[2]).second);
            return true;
        });
    for (auto& [id, w] : shapes) std::sort(w.pts.begin(), w.pts.end());
    for (auto& [k, p] : picks)
        if (const auto i = shapes.find(p.shape); i != shapes.end())
            for (std::size_t j = 1; j < i->second.pts.size(); ++j) {
                const auto &a = i->second.pts[j - 1], &b = i->second.pts[j];
                p.size += metres(std::get<1>(a), std::get<2>(a), std::get<1>(b), std::get<2>(b));
            }
    for (auto& [k, v] : by_key) {
        if (few && k.second.empty() && v.size() > 1) { // (no direction told: the way back is a shape that ends elsewhere)
            struct Ends {
                double la, lo, la2, lo2;
            };
            std::vector<Ends> kept;
            const int most = v.front()->n;
            std::stable_sort(v.begin(), v.end(), [](const Pick* a, const Pick* b) { return a->size > b->size; });
            for (const Pick* p : v) {
                const auto i = shapes.find(p->shape);
                if (i == shapes.end() || i->second.pts.size() < 2 || p->n * 4 < most) continue;
                const auto &a = i->second.pts.front(), &b = i->second.pts.back();
                const Ends e{std::get<1>(a), std::get<2>(a), std::get<1>(b), std::get<2>(b)};
                if (std::any_of(kept.begin(), kept.end(), [&](const Ends& o) { return metres(o.la, o.lo, e.la, e.lo) < 400 || metres(o.la2, o.lo2, e.la2, e.lo2) < 400; })) continue;
                kept.push_back(e);
                best[{k.first, k.second, p->shape}] = p;
            }
            if (!kept.empty()) continue;
        }
        const Pick* p = usual(v);
        auto& b = best[{k.first, k.second, std::string()}];
        if (!b || p->n >= b->n) b = p;
        if (!few || k.second.empty() || b != p) continue;
        // The other ways of that direction. An agency may run a long line in stretches, each a trip of its own (Lucca -
        // Viareggio, Viareggio - Forte dei Marmi, Forte dei Marmi - Massa): the usual one alone is a third of it.
        struct Had {
            const Pick* p;
            std::pair<double, double> a, z; // its ends
            double fresh;                   // how much of it none of those before it goes along (0..1)
        };
        const int most = v.front()->n;
        std::vector<Had> kept;
        std::set<std::pair<int, int>> been; // squares of ~200 m
        const auto look = [&](const Pick* o) {
            const auto i = shapes.find(o->shape);
            if (i == shapes.end() || i->second.pts.size() < 2) return;
            const auto& q = i->second.pts;
            const double wide = 0.0018 / (std::max)(0.2, std::cos(std::get<1>(q[0]) * 0.0174533));
            const auto at = [&](double la, double lo) { return std::pair<int, int>(static_cast<int>(std::floor(la / 0.0018)), static_cast<int>(std::floor(lo / wide))); };
            std::vector<std::pair<int, int>> mine;
            double all = 0, fresh = 0;
            for (std::size_t j = 1; j < q.size(); ++j) {
                const double la = std::get<1>(q[j - 1]), lo = std::get<2>(q[j - 1]), la2 = std::get<1>(q[j]), lo2 = std::get<2>(q[j]), l = metres(la, lo, la2, lo2);
                const int n = (std::max)(1, static_cast<int>(std::ceil(l / 60)));
                for (int m = 0; m < n; ++m) {
                    const auto c = at(la + (la2 - la) * (m + 0.5) / n, lo + (lo2 - lo) * (m + 0.5) / n);
                    bool old = false;
                    for (int x = -1; x <= 1; ++x)
                        for (int y = -1; y <= 1; ++y) old |= been.count({c.first + x, c.second + y}) > 0;
                    all += l / n;
                    if (!old) fresh += l / n;
                    mine.push_back(c);
                }
            }
            if (all < 1) return;
            const Had h{o, {std::get<1>(q.front()), std::get<2>(q.front())}, {std::get<1>(q.back()), std::get<2>(q.back())}, fresh / all};
            const auto near_to = [](const std::pair<double, double>& x, const std::pair<double, double>& y) { return metres(x.first, x.second, y.first, y.second) < 300; };
            if (!kept.empty()) {
                // (the same one over again: another door of the same terminal)
                if (fresh < 150 && std::any_of(kept.begin(), kept.end(), [&](const Had& g) { return near_to(g.a, h.a) && near_to(g.z, h.z) && std::fabs(g.p->size - o->size) < 300; })) return;
                // Renew (Ovi 2026-12-29, 176 Pavia-Binasco-Assago): a line's own
                // list used to bypass this filter, so every shape became a
                // "Percorso": near-identical 31/32/34 km ways and pieces of
                // the whole line. Keep only ways that really go somewhere new
                // (a branch, or a stretch chaining on: fresh >= 0.7 below).
                // Correction (Ovi, expert, 2026-12-30): Binasco-Pavia starting
                // at Binasco does not exist in reality; re-reading the 175 PDF
                // columns, they are whole-line corse, NS (no stop) included,
                // not tronchi. So no frequent-tronco exception: repetition in
                // a feed is not proof of a real intermediate terminus. A piece
                // of the whole line (one end an intermediate stop, the rest
                // already covered) is not a percorso of the line, however
                // often the feed repeats it; only real line termini and ways
                // going somewhere new stay.
                if (h.fresh < 0.25 || fresh < 1000) return;
                if (o->n < 2 && h.fresh < 0.7) return; // a one-off shape is not a percorso of the line
            }
            been.insert(mine.begin(), mine.end());
            kept.push_back(h);
        };
        look(p);
        if (kept.empty()) continue;
        for (const Pick* o : v)
            if (o != p && kept.size() < 10) look(o);
        std::vector<char> on(kept.size(), 0); // 1: of the chain
        on[0] = 1;
        for (bool more = true; more;) {
            more = false;
            for (std::size_t i = 1; i < kept.size(); ++i) {
                if (on[i] || kept[i].fresh < 0.7 || kept[i].p->n * 4 < most) continue;
                for (std::size_t j = 0; j < kept.size() && !on[i]; ++j)
                    if (on[j] && (metres(kept[i].a.first, kept[i].a.second, kept[j].z.first, kept[j].z.second) < 300 ||
                                  metres(kept[i].z.first, kept[i].z.second, kept[j].a.first, kept[j].a.second) < 300))
                        on[i] = 1, more = true;
            }
        }
        for (std::size_t i = 1; i < kept.size(); ++i) best[{k.first, k.second, kept[i].p->shape}] = kept[i].p, part_of[kept[i].p] = on[i] ? 1 : 2;
    }
    const auto shape_of = [&](const Pick& p) -> Way* {
        const auto i = p.shape.empty() ? shapes.end() : shapes.find(p.shape);
        return i == shapes.end() || i->second.pts.size() < 2 ? nullptr : &i->second;
    };
    const bool small_ = z.size_of("stop_times.txt") < (300ull << 20);
    std::set<std::string> left;
    for (const auto& [k, p] : best)
        if ((small_ || !shape_of(*p)) && !trips.count(p->trip)) trips[p->trip], left.insert(p->trip);
    if (!left.empty()) {
        std::size_t since = 0; // (a trip's stops stand together)
        z.table("stop_times.txt", {"trip_id", "stop_id", "stop_sequence"}, [&](const auto& r) {
            if (const auto i = trips.find(r[0]); i != trips.end() && (left.count(r[0]) || i->second.lo != INT_MAX)) {
                auto& w = i->second;
                const int q = std::atoi(r[2].c_str());
                if (q < w.lo) w.lo = q, w.first = r[1];
                if (q > w.hi) w.hi = q, w.last = r[1];
                if (w.stops++ == 0) left.erase(r[0]);
                since = 0;
            }
            return !left.empty() || ++since < 200000;
        });
    }
    std::map<std::string, GtfsStop> stops;
    z.table("stops.txt", {"stop_id", "stop_name", "stop_lat", "stop_lon"}, [&](const auto& r) {
        double la = std::strtod(r[2].c_str(), nullptr), lo = std::strtod(r[3].c_str(), nullptr);
        if (!std::isfinite(la) || la < -90 || la > 90) la = 0;   // NaN coordinates poison preview sorting/tiles
        if (!std::isfinite(lo) || lo < -180 || lo > 180) lo = 0;
        stops[r[0]] = {r[1], la, lo};
        return true;
    });
    const auto nearest = [&](double la, double lo) -> std::string {
        const std::string* b = nullptr;
        double bd = 400;
        for (const auto& [id, s] : stops)
            if (std::fabs(s.lat - la) < 0.004)
                if (const double m = metres(la, lo, s.lat, s.lon); m < bd) bd = m, b = &s.name;
        return b ? *b : std::string();
    };
    const auto inside = [&](double la, double lo) {
        // (some way out of town still counts: a suburb's line)
        const double a = (std::max)(0.05, (near_->n - near_->s) * 0.25), b = (std::max)(0.05, (near_->e - near_->w) * 0.25);
        return la > near_->s - a && la < near_->n + a && lo > near_->w - b && lo < near_->e + b;
    };
    struct Row {
        int rank;
        bool here;
        LineVariant v;
        std::string dir;
        int runs = 0;
    };
    std::vector<Row> rows;
    for (const auto& [k, p] : best) {
        const auto& r = routes[std::get<0>(k)];
        Row row{r.rank, near_ == nullptr, {}, std::get<1>(k), p->n};
        auto& v = row.v;
        v.ref = r.shorty.empty() ? r.longy : r.shorty;
        v.name = r.shorty.empty() ? p->head : r.shorty + (p->head.empty() ? (r.longy.empty() ? "" : ": " + r.longy) : " -> " + p->head);
        v.gtfs_shape = p->trip;
        v.gtfs_zip = zip;
        v.op = firm_of(r.agency);
        if (!r.shorty.empty()) v.whole = short_text(r.longy);
        if (const auto k1 = part_of.find(p); k1 != part_of.end()) v.part = k1->second;
        if (const auto t = trips.find(p->trip); t != trips.end() && t->second.stops) {
            v.stops = t->second.stops;
            for (const bool first : {true, false})
                if (const auto s = stops.find(first ? t->second.first : t->second.last); s != stops.end()) {
                    (first ? v.from : v.to) = s->second.name;
                    if (first) v.lat = s->second.lat, v.lon = s->second.lon;
                    row.here = row.here || inside(s->second.lat, s->second.lon);
                }
        }
        if (Way* w = shape_of(*p)) {
            const auto& q = w->pts;
            double m = 0;
            for (std::size_t i = 0; i + 1 < q.size(); ++i) m += metres(std::get<1>(q[i]), std::get<2>(q[i]), std::get<1>(q[i + 1]), std::get<2>(q[i + 1]));
            v.km = m / 1000;
            if (v.lat == 0 && v.lon == 0) v.lat = std::get<1>(q.front()), v.lon = std::get<2>(q.front());
            if (v.from.empty()) v.from = nearest(std::get<1>(q.front()), std::get<2>(q.front()));
            if (v.to.empty()) v.to = nearest(std::get<1>(q.back()), std::get<2>(q.back()));
            for (std::size_t i = 0; i < q.size() && !row.here; ++i) row.here = inside(std::get<1>(q[i]), std::get<2>(q[i]));
        }
        if (v.to.empty()) v.to = p->head;
        if (near_) v.place = near_->name, v.cc = near_->cc;
        rows.push_back(std::move(row));
    }
    // (a whole country's file has an "8" in every town: the ones of this city, if it has any)
    if ((want.empty() && near_) || std::any_of(rows.begin(), rows.end(), [](const Row& r) { return r.here; })) std::erase_if(rows, [](const Row& r) { return !r.here; });
    std::sort(rows.begin(), rows.end(), [of](const Row& a, const Row& b) {
        if (of && a.runs != b.runs) return a.runs > b.runs; // (the way it goes most of the time)
        return std::tie(a.rank, a.v.op, a.v.ref, a.dir, a.v.gtfs_shape) < std::tie(b.rank, b.v.op, b.v.ref, b.dir, b.v.gtfs_shape);
    });
    // Dedupe: same line, same ends, near same length/stops = same percorso
    // drawn twice by the agency (another door of the terminal, a shape
    // version). Rows are sorted most-run first for a line's own list, so
    // the kept one is the way it really goes most of the time.
    std::vector<Row> deduped;
    for (auto& r : rows) {
        const bool dup = std::any_of(deduped.begin(), deduped.end(), [&](const Row& g) {
            return g.v.ref == r.v.ref && g.v.op == r.v.op && g.dir == r.dir && g.v.part == r.v.part &&
                   !r.v.from.empty() && g.v.from == r.v.from && g.v.to == r.v.to &&
                   std::fabs(g.v.km - r.v.km) <= (std::max)(0.5, g.v.km * 0.08) &&
                   std::abs(g.v.stops - r.v.stops) <= 2;
        });
        if (!dup) deduped.push_back(std::move(r));
    }
    rows = std::move(deduped);
    for (auto& r : rows) {
        if (out.size() >= (want.empty() ? 4000u : 400u)) break;
        out.push_back(std::move(r.v));
    }
    if (out.empty()) {
        err = tr_lit("Ese GTFS no tiene esa línea");
        log::info(std::string("search_gtfs: ") + (routes.empty() ? "nessuna route" : "route senza corse/varianti") +
                  " per ref=" + (of ? of->ref : line) + " routes=" + std::to_string(routes.size()) +
                  " picks=" + std::to_string(picks.size()) + " bare=" + std::to_string(bare.size()) +
                  " best=" + std::to_string(best.size()) + " in " + zip.filename().string());
    }
    if (few) complete_ways(z, zip, out);
    return out;
}

std::vector<GtfsNear> gtfs_near(const fs::path& zip, const std::function<bool(double, double)>& here, double least) {
    std::vector<GtfsNear> out;
    Zip z(zip);
    if (!z.ok) return out;
    std::map<std::string, std::pair<std::string, std::string>> lines; // route -> its number and name
    z.table("routes.txt", {"route_id", "route_short_name", "route_long_name", "route_type"}, [&](const auto& r) {
        const std::string no = number_of_route(r[1], r[0], r[2]);
        if (bus_type(trimmed(r[3]))) lines[r[0]] = {no.empty() ? r[2] : no, r[2]};
        return true;
    });
    std::map<std::tuple<std::string, std::string, std::string>, std::pair<int, std::string>> used; // route, direction, shape
    std::map<std::tuple<std::string, std::string, std::string>, std::string> stands; // -> a trip of it
    z.table("trips.txt", {"route_id", "trip_headsign", "direction_id", "shape_id", "trip_id"}, [&](const auto& r) {
        if (r[3].empty() || !lines.count(r[0])) return true;
        auto& u = used[{r[0], r[2], r[3]}];
        if (u.first++ == 0) u.second = r[1], stands[{r[0], r[2], r[3]}] = r[4];
        return true;
    });
    std::map<std::pair<std::string, std::string>, std::pair<int, std::string>> best; // route, direction -> its usual shape
    for (const auto& [k, u] : used) {
        auto& b = best[{std::get<0>(k), std::get<1>(k)}];
        if (u.first > b.first) b = {u.first, std::get<2>(k)};
    }
    std::map<std::string, std::vector<std::tuple<int, double, double>>> pts;
    for (const auto& [k, b] : best) pts[b.second];
    z.table("shapes.txt", {"shape_id", "shape_pt_lat", "shape_pt_lon", "shape_pt_sequence"}, [&](const auto& r) {
        if (const auto i = pts.find(r[0]); i != pts.end())
            i->second.emplace_back(std::atoi(r[3].c_str()), shape_point(r[1], r[2]).first, shape_point(r[1], r[2]).second);
        return true;
    });
    for (const auto& [k, b] : best) {
        auto& p = pts[b.second];
        std::sort(p.begin(), p.end());
        std::vector<std::pair<double, double>> run;
        double l = 0, seen = 0, whole = 0; // metres: of this stretch, up to here, of all of it
        for (std::size_t i = 1; i < p.size(); ++i) whole += metres(std::get<1>(p[i - 1]), std::get<2>(p[i - 1]), std::get<1>(p[i]), std::get<2>(p[i]));
        const std::tuple<int, double, double>* was = nullptr;
        const auto end = [&] {
            if (l >= least) {
                GtfsNear n;
                n.metres = l;
                n.shape = run;
                n.ref = lines[k.first].first;
                n.to = used[{k.first, k.second, b.second}].second;
                n.name = n.ref + (n.to.empty() ? "" : " -> " + n.to);
                n.zip = zip;
                n.trip = stands[{k.first, k.second, b.second}];
                n.before = seen - l;
                n.whole = whole;
                out.push_back(std::move(n));
            }
            run.clear();
            l = 0;
        };
        for (const auto& pt : p) {
            const auto& [q, la, lo] = pt;
            const double leg = was ? metres(std::get<1>(*was), std::get<2>(*was), la, lo) : 0.0;
            was = &pt;
            if (!here(la, lo)) {
                end();
                seen += leg;
                continue;
            }
            seen += leg;
            if (!run.empty()) l += std::hypot((la - run.back().first) * 111195.0, (lo - run.back().second) * 111195.0 * std::cos(la * 0.0174533));
            run.emplace_back(la, lo);
        }
        end();
    }
    std::sort(out.begin(), out.end(), [](const GtfsNear& a, const GtfsNear& b) { return a.metres > b.metres; });
    return out;
}

std::vector<fs::path> gtfs_files(const Options& o) {
    std::vector<fs::path> v;
    const auto add = [&](const fs::path& p) {
        if (!p.empty() && std::find(v.begin(), v.end(), p) == v.end()) v.push_back(p);
    };
    add(o.gtfs_zip);
    for (const auto& l : o.lines) add(l.gtfs_zip);
    for (const auto& p : o.gtfs_more) add(p);
    return v;
}

std::vector<GtfsNear> gtfs_near(const Options& o, const std::function<bool(double, double)>& here, double least) {
    std::vector<GtfsNear> out;
    std::set<std::string> had; // (two files with the same city: each line from the first that has it)
    for (const auto& z : gtfs_files(o)) {
        auto v = gtfs_near(z, here, least);
        std::set<std::string> refs;
        for (auto& n : v) {
            if (had.count(n.ref)) continue;
            refs.insert(n.ref);
            out.push_back(std::move(n));
        }
        had.insert(refs.begin(), refs.end());
    }
    std::stable_sort(out.begin(), out.end(), [](const GtfsNear& a, const GtfsNear& b) { return a.metres > b.metres; });
    return out;
}

int left_hand_in(const std::string& cc) {
    static const std::set<std::string> kLeft = {"GB", "IE", "AU", "NZ", "JP", "IN", "ZA", "CY", "MT", "HK", "MY", "SG", "TH", "ID",
                                                "KE", "LK", "PK", "BD", "JM", "TT", "GY", "SR", "ZW", "ZM", "NA", "BW", "MZ", "MO"};
    return cc.empty() ? -1 : kLeft.count(cc) > 0 ? 1 : 0;
}

namespace {
// The agency gives no more than its stops: the way between them, by the streets. False: nobody gave the streets.
bool draw_by_streets(const LineVariant& v, GtfsTrip& out, std::string& err) {
    std::vector<std::pair<double, double>> at;
    double whole = 0;
    for (const auto& s : out.stops) {
        if (!at.empty()) whole += metres(at.back().first, at.back().second, s.lat, s.lon);
        at.emplace_back(s.lat, s.lon);
    }
    if (at.size() < 2 || whole < 100 || whole > 150000) return true; // (a coach across a country: as it is)
    std::string ref;
    for (const char c : trimmed(v.ref))
        if (std::isalnum(static_cast<unsigned char>(c)) || c == ' ' || c == '-' || c == '.' || c == '/') ref += c;
    const std::string kinds = "motorway|motorway_link|trunk|trunk_link|primary|primary_link|secondary|secondary_link|tertiary|tertiary_link|unclassified|residential|"
                              "living_street|busway|road|bus_guideway";
    OsmData d;
    for (std::size_t i = 0; i + 1 < at.size();) { // some 45 km at a time
        std::string ways;
        int had = 0; // how far round the stretch being written looks
        double l = 0;
        for (; i + 1 < at.size() && l < 45000; ++i) {
            const double gap = metres(at[i].first, at[i].second, at[i + 1].first, at[i + 1].second);
            l += gap;
            // (the further apart two stops, the further the road between them may go round: a mountain's)
            const int r = gap < 700 ? 250 : gap < 1200 ? 600 : gap < 5000 ? 1500 : 3000;
            char b[96];
            if (r != had) {
                if (had) ways += ");";
                ways += "way[highway~\"^(" + kinds + (r < 1000 ? "|service" : "") + ")$\"](around:" + std::to_string(r);
                std::snprintf(b, sizeof(b), ",%.5f,%.5f", at[i].first, at[i].second);
                ways += b;
                had = r;
            }
            std::snprintf(b, sizeof(b), ",%.5f,%.5f", at[i + 1].first, at[i + 1].second);
            ways += b;
        }
        std::string q = "[out:json][timeout:60];(" + ways + ");)->.w;.w out body;node(w.w);out skel qt;rel(bw.w)[type=restriction];out body;";
        if (!ref.empty()) q += "rel(bw.w)[type=route][route~\"^(bus|trolleybus|minibus)$\"][ref=\"" + ref + "\"];out body;";
        const auto t = overpass_quick(q, err);
        if (t.empty()) return false;
        if (!parse_osm_json(t, d)) {
            err = tr_lit("Respuesta ilegible de OpenStreetMap");
            return false;
        }
    }
    err.clear();
    auto way = way_by_stops(d, at, left_hand_in(v.cc), ref);
    double l = 0;
    for (std::size_t i = 1; i < way.size(); ++i) l += metres(way[i - 1].first, way[i - 1].second, way[i].first, way[i].second);
    log::info("gtfs: line " + v.ref + " has no drawn way: " + std::to_string(at.size()) + " stops, " + std::to_string(d.ways.size()) + " streets, " +
              std::to_string(static_cast<int>(l)) + " m (" + std::to_string(static_cast<int>(whole)) + " m straight)");
    if (l > whole * 0.7) out.shape = std::move(way);
    return true;
}
} // namespace

bool line_trip(const Options& o, const LineVariant& v, GtfsTrip& out, std::string& err) {
    if (!is_place(v)) return gtfs_trip(v.gtfs_zip.empty() ? o.gtfs_zip : v.gtfs_zip, v.gtfs_shape, out, err) && (out.drawn || draw_by_streets(v, out, err));
    out.shape = {{v.lat, v.lon - 0.0002}, {v.lat, v.lon + 0.0002}}; // (only until the streets are here: see street_by)
    return true;
}

namespace {
int seconds_of(const char* p, const char* e); // (gtfs_times.inc.cpp)
// Points in the order their numbers say. Some agencies leave the numbers empty, give them all the same one or number them
// by another order than the bus goes: then it is the order (of the file, or of the hours) that makes the shortest way.
template <class T, class At> void in_order(std::vector<T>& v, const std::function<double(const T&)>& number, const std::function<double(const T&)>& hour, At at) {
    if (v.size() < 3) return;
    const auto length = [&](const std::vector<T>& w) {
        double l = 0;
        for (std::size_t i = 1; i < w.size(); ++i) {
            const auto a = at(w[i - 1]), b = at(w[i]);
            l += metres(a.first, a.second, b.first, b.second);
        }
        return l;
    };
    auto best = v;
    std::stable_sort(best.begin(), best.end(), [&](const T& a, const T& b) { return number(a) < number(b); });
    bool same = false;
    for (std::size_t i = 1; i < best.size(); ++i) same |= number(best[i]) == number(best[i - 1]);
    double l = length(best) * (same ? 1.0 : 0.6); // (numbers that say something are believed unless the way is absurd)
    const auto other = [&](std::vector<T> w) {
        if (const double q = length(w); q < l) l = q, best = std::move(w);
    };
    other(v);
    if (hour) {
        auto w = v;
        std::stable_sort(w.begin(), w.end(), [&](const T& a, const T& b) { return hour(a) < hour(b); });
        other(std::move(w));
    }
    v = std::move(best);
}

// Some files have the ways drawn and do not say whose each one is (Curitiba's trips.txt has no shape_id). It is the one
// that goes by all of a trip's stops, in their order; of a longer one, the part between its first and its last.
std::vector<std::pair<double, double>> loose_shape(Zip& z, const std::vector<GtfsStop>& stops) {
    using P = std::pair<double, double>;
    std::vector<P> best;
    if (stops.size() < 4 || z.size_of("shapes.txt") == 0 || z.size_of("shapes.txt") > (300ull << 20)) return best;
    double least = 1e18;
    const auto judge = [&](std::vector<std::pair<int, P>>& raw) {
        const auto& mid = stops[stops.size() / 2];
        if (raw.size() < 2 || std::none_of(raw.begin(), raw.end(), [&](const auto& p) { return metres(mid.lat, mid.lon, p.second.first, p.second.second) < 400; })) return;
        std::stable_sort(raw.begin(), raw.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        std::vector<double> run(raw.size(), 0.0);
        for (std::size_t i = 1; i < raw.size(); ++i)
            run[i] = run[i - 1] + metres(raw[i - 1].second.first, raw[i - 1].second.second, raw[i].second.first, raw[i].second.second);
        std::size_t at = 0, a = 0, hit = 0;
        double sum = 0, from = 0, to = 0;
        for (const auto& s : stops) {
            double d = 60, where = -1;
            std::size_t seg = 0;
            const double kx = 111195.0 * std::cos(s.lat * 0.0174533);
            for (std::size_t i = at; i + 1 < raw.size(); ++i) {
                if (where >= 0 && run[i] > where + 300) break; // (it comes by here again later: not yet)
                const double ax = (raw[i].second.second - s.lon) * kx, ay = (raw[i].second.first - s.lat) * 111195.0;
                const double bx = (raw[i + 1].second.second - s.lon) * kx, by = (raw[i + 1].second.first - s.lat) * 111195.0;
                const double dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy, t = l2 > 0 ? std::clamp(-(ax * dx + ay * dy) / l2, 0.0, 1.0) : 0.0;
                if (const double q = std::hypot(ax + dx * t, ay + dy * t); q < d - 0.5) d = q, where = run[i] + (run[i + 1] - run[i]) * t, seg = i;
            }
            if (where < 0) continue;
            if (hit++ == 0) from = where, a = seg;
            sum += d, at = seg, to = where;
        }
        if (hit * 10 < stops.size() * 9) return;
        const double cost = sum / static_cast<double>(hit) + static_cast<double>(stops.size() - hit) * 30 + (from + run.back() - to) / 100;
        if (sum > 25.0 * static_cast<double>(hit) || cost >= least) return;
        least = cost;
        best.clear();
        for (std::size_t i = a; i < raw.size() && i <= at + 1; ++i) best.push_back(raw[i].second);
    };
    std::vector<std::pair<int, P>> raw;
    std::string id;
    z.table("shapes.txt", {"shape_id", "shape_pt_lat", "shape_pt_lon", "shape_pt_sequence"}, [&](const auto& r) {
        if (r[0] != id) judge(raw), raw.clear(), id = r[0];
        raw.push_back({std::atoi(r[3].c_str()), shape_point(r[1], r[2])});
        return true;
    });
    judge(raw);
    return best;
}

// The hours an agency leaves out (it gives those of a few stops), by the way between the ones it gives.
void fill_hours(std::vector<GtfsStop>& v) {
    for (std::size_t a = 0; a + 1 < v.size();) {
        std::size_t b = a + 1;
        while (b < v.size() && v[b].at < 0) ++b;
        if (b < v.size() && b > a + 1 && v[a].at >= 0) {
            std::vector<double> run{0.0};
            for (std::size_t i = a + 1; i <= b; ++i) run.push_back(run.back() + metres(v[i - 1].lat, v[i - 1].lon, v[i].lat, v[i].lon));
            if (run.back() > 1)
                for (std::size_t i = a + 1; i < b; ++i) v[i].at = v[a].at + static_cast<int>((v[b].at - v[a].at) * run[i - a] / run.back());
        }
        a = b;
    }
}
} // namespace

bool gtfs_trip(const fs::path& zip, const std::string& trip_id, GtfsTrip& out, std::string& err) {
    Zip z(zip);
    if (!z.ok) {
        err = tr_lit("No se pudo abrir el archivo GTFS (.zip)");
        return false;
    }
    std::string shape;
    z.table("trips.txt", {"trip_id", "shape_id"}, [&](const auto& r) {
        if (r[0] != trip_id) return true;
        shape = r[1];
        return false;
    });
    struct Halt {
        int no = 0, at = -1; // its number, the hour (seconds)
        std::string id;
        double lat = 0, lon = 0;
    };
    std::vector<Halt> seq;
    std::size_t since = 0; // (a trip's stops stand together: no need to read the other millions)
    z.table("stop_times.txt", {"trip_id", "stop_id", "stop_sequence", "departure_time", "arrival_time"}, [&](const auto& r) {
        if (r[0] == trip_id) {
            const std::string& t = r[3].empty() ? r[4] : r[3];
            seq.push_back({std::atoi(r[2].c_str()), seconds_of(t.data(), t.data() + t.size()), r[1], 0, 0}), since = 0;
        }
        return seq.empty() || ++since < 200000;
    });
    if (seq.empty() && !shape.empty()) { // (the United Kingdom's file: one trip in five has no times. Another one of the same way)
        std::string route, dir, other;
        std::unordered_map<std::string, std::pair<std::string, std::string>> same;
        z.table("trips.txt", {"trip_id", "shape_id", "route_id", "direction_id"}, [&](const auto& r) {
            if (r[1] != shape) return true;
            if (r[0] == trip_id) route = r[2], dir = r[3];
            else same[r[0]] = {r[2], r[3]};
            return true;
        });
        since = 0;
        z.table("stop_times.txt", {"trip_id", "stop_id", "stop_sequence", "departure_time", "arrival_time"}, [&](const auto& r) {
            if (other.empty())
                if (const auto i = same.find(r[0]); i != same.end() && i->second.first == route && i->second.second == dir) other = r[0];
            if (!other.empty() && r[0] == other) {
                const std::string& t = r[3].empty() ? r[4] : r[3];
                seq.push_back({std::atoi(r[2].c_str()), seconds_of(t.data(), t.data() + t.size()), r[1], 0, 0}), since = 0;
            }
            return seq.empty() || ++since < 200000;
        });
    }
    std::map<std::string, GtfsStop> stops;
    std::set<std::string> need;
    for (const auto& s : seq) need.insert(s.id);
    z.table("stops.txt", {"stop_id", "stop_name", "stop_lat", "stop_lon", "platform_code"}, [&](const auto& r) {
        if (need.count(r[0])) stops[r[0]] = {r[1], std::strtod(r[2].c_str(), nullptr), std::strtod(r[3].c_str(), nullptr), -1, r[4]};
        return true;
    });
    std::erase_if(seq, [&](Halt& s) {
        const auto i = stops.find(s.id);
        if (i != stops.end()) s.lat = i->second.lat, s.lon = i->second.lon;
        return i == stops.end();
    });
    const bool timed = std::count_if(seq.begin(), seq.end(), [](const Halt& s) { return s.at >= 0; }) == static_cast<std::ptrdiff_t>(seq.size());
    in_order<Halt>(seq, [](const Halt& s) { return static_cast<double>(s.no); }, timed ? [](const Halt& s) { return static_cast<double>(s.at); } : std::function<double(const Halt&)>{},
                   [](const Halt& s) { return std::pair{s.lat, s.lon}; });
    for (const auto& s : seq) {
        out.stops.push_back(stops[s.id]);
        out.stops.back().at = s.at >= 0 && seq.front().at >= 0 ? (std::max)(0, s.at - seq.front().at) : -1;
    }
    fill_hours(out.stops);
    if (!shape.empty()) {
        std::vector<std::pair<int, std::pair<double, double>>> pts;
        z.table("shapes.txt", {"shape_id", "shape_pt_lat", "shape_pt_lon", "shape_pt_sequence"}, [&](const auto& r) {
            if (r[0] == shape)
                pts.push_back({std::atoi(r[3].c_str()), shape_point(r[1], r[2])});
            return true;
        });
        using P = std::pair<int, std::pair<double, double>>;
        in_order<P>(pts, [](const P& p) { return static_cast<double>(p.first); }, {}, [](const P& p) { return p.second; });
        for (const auto& p : pts) out.shape.push_back(p.second);
    }
    if (out.shape.size() < 2) out.shape = loose_shape(z, out.stops);
    out.drawn = out.shape.size() >= 2;
    if (out.shape.size() < 2)
        for (const auto& s : out.stops) out.shape.emplace_back(s.lat, s.lon);
    if (out.shape.size() < 2) {
        err = tr_lit("El GTFS no trae el recorrido de esa línea");
        return false;
    }
    return true;
}


#include "gtfs_times.inc.cpp"
#include "line_index.inc.cpp"
#include "old_lines.inc.cpp"

} // namespace omsi::routegen
