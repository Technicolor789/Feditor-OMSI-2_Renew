#include "routegen/netex_import.hpp"

#include "omsi/safe_crt.hpp"

#include "../../third_party/miniz/miniz.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <unordered_map>
#include <utility>

namespace omsi::routegen {
namespace fs = std::filesystem;
namespace {

constexpr std::uint64_t kMaxXml = 2ull << 30; // 2 GB decompressed, streaming
constexpr std::size_t kMaxJourneys = 3000000;
constexpr std::size_t kMaxPassing = 30000000;

std::string lower_of(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    const auto e = s.find_last_not_of(" \t\r\n");
    return b == std::string::npos ? std::string() : s.substr(b, e - b + 1);
}
std::string local_name(const std::string& q) {
    const auto c = q.rfind(':');
    return c == std::string::npos ? q : q.substr(c + 1);
}
std::string decode_entities(std::string s) {
    for (const auto& [a, b] : {std::pair{"&amp;", "&"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}})
        for (std::size_t p = 0; (p = s.find(a, p)) != std::string::npos;) s.replace(p, std::strlen(a), b);
    return s;
}
int time_seconds(const std::string& t) { // "HH:MM:SS" (may pass midnight) -> seconds, -1 unknown
    int h = 0, m = 0, s = 0;
    if (omsi::safe_crt::scan(t.c_str(), "%d:%d:%d", &h, &m, &s) < 2) return -1;
    return h * 3600 + m * 60 + s;
}
std::string gtfs_time(int sec) {
    if (sec < 0) sec = 0;
    char b[16];
    std::snprintf(b, sizeof(b), "%02d:%02d:%02d", sec / 3600, (sec / 60) % 60, sec % 60);
    return b;
}
std::string ymd(const std::string& iso) { // 2026-12-29... -> 20261229
    std::string o;
    for (char c : iso)
        if (std::isdigit(static_cast<unsigned char>(c))) o += c;
        else if (o.size() >= 8) break;
    return o.size() >= 8 ? o.substr(0, 8) : std::string();
}
std::string dmy(const std::string& y) {
    return y.size() == 8 ? y.substr(6, 2) + "/" + y.substr(4, 2) + "/" + y.substr(0, 4) : y;
}
std::string csv_cell(const std::string& s) {
    if (s.find_first_of(",\"\r\n") == std::string::npos) return s;
    std::string o = "\"";
    for (char c : s) o += c == '"' ? "\"\"" : std::string(1, c);
    return o + "\"";
}

struct Operator { std::string id, name; };
struct Line { std::string id, code, name, op, mode; };
struct Stop { std::string id, name; double lat = 0, lon = 0; bool has_xy = false; };
struct PatternPoint { std::string id, ssp; int order = 0; };
struct Pattern { std::string id, line, route; std::vector<PatternPoint> points; };
struct Passing { std::string point; int arr = -1, dep = -1, order = 0, day_offset = 0; };
struct Journey {
    std::string id, line, pattern, day_type, route, direction;
    int departure = -1;
    std::vector<Passing> passing;
};
struct DayType { std::string id, name; bool days[7] = {true, true, true, true, true, true, true}; bool known = false; };
struct Period { std::string id, from, to; };
struct Assignment { std::string day_type, period, date; bool available = true; };

struct Model {
    std::vector<Operator> operators;
    std::vector<Line> lines;
    std::unordered_map<std::string, Stop> stops;        // ScheduledStopPoint id -> stop
    std::unordered_map<std::string, Stop> places;       // StopPlace/Quay id -> place
    std::unordered_map<std::string, std::string> assign; // SSP id -> Quay/StopPlace id
    std::unordered_map<std::string, std::string> route_line;
    std::vector<Pattern> patterns;
    std::vector<Journey> journeys;
    std::vector<DayType> day_types;
    std::vector<Period> periods;
    std::vector<Assignment> assignments;
    std::string valid_from, valid_to;
    bool saw_netex = false;
};

// Streaming XML event parser: fed decompressed chunks, keeps only the tag
// stack and the object being read. No DOM, so a regional file stays light.
struct Parser {
    Model m;
    std::string buf;
    std::vector<std::string> stack;
    // current objects (index into model vectors, -1 none)
    int op = -1, line = -1, pattern = -1, journey = -1, day_type = -1, period = -1;
    std::string stop_id, place_id; // current ScheduledStopPoint / StopPlace|Quay
    std::string assign_ssp, assign_place;
    std::string text;
    std::size_t passing_total = 0;
    bool too_big = false;

    static std::string attr(const std::string& tag, const char* name) {
        const std::string key = std::string(" ") + name + "=";
        std::size_t p = tag.find(key);
        if (p == std::string::npos) return {};
        p += key.size();
        if (p >= tag.size() || (tag[p] != '"' && tag[p] != '\'')) return {};
        const char q = tag[p++];
        const auto e = tag.find(q, p);
        return e == std::string::npos ? std::string() : decode_entities(tag.substr(p, e - p));
    }
    bool in(const char* name) const {
        return std::find(stack.begin(), stack.end(), name) != stack.end();
    }
    void feed(const char* data, std::size_t n) {
        buf.append(data, n);
        std::size_t at = 0;
        while (true) {
            const auto lt = buf.find('<', at);
            if (lt == std::string::npos) {
                text.append(buf, at, buf.size() - at);
                if (text.size() > 65536) text.erase(0, text.size() - 65536);
                buf.clear();
                return;
            }
            if (lt > at) text.append(buf, at, lt - at);
            const auto gt = buf.find('>', lt);
            if (gt == std::string::npos) {
                buf.erase(0, lt);
                if (buf.size() > (1u << 20)) { too_big = true; buf.clear(); }
                return;
            }
            handle_tag(buf.substr(lt + 1, gt - lt - 1));
            text.clear();
            at = gt + 1;
        }
    }
    void handle_tag(const std::string& raw) {
        if (raw.empty() || raw[0] == '?' || raw[0] == '!') return; // xml decl, comments, doctype
        const bool closing = raw[0] == '/';
        const bool self_close = !closing && raw.back() == '/';
        std::string body = closing ? raw.substr(1) : raw;
        const auto sp = body.find_first_of(" \t\r\n/");
        const std::string name = local_name(body.substr(0, sp));
        if (name == "PublicationDelivery" || name == "CompositeFrame" || name == "ServiceFrame" ||
            name == "TimetableFrame" || name == "SiteFrame" || name == "ResourceFrame")
            m.saw_netex = true;
        if (closing) {
            close_element(name, trim(decode_entities(text)));
            if (!stack.empty() && stack.back() == name) stack.pop_back();
            else {
                const auto it = std::find(stack.rbegin(), stack.rend(), name);
                if (it != stack.rend()) stack.erase(std::next(it).base(), stack.end());
            }
            return;
        }
        open_element(name, body);
        if (self_close) close_element(name, "");
        else stack.push_back(name);
    }
    void open_element(const std::string& name, const std::string& body) {
        const std::string id = attr(body, "id"), ref = attr(body, "ref");
        const int order = std::atoi(attr(body, "order").c_str());
        if (name == "Operator" || name == "Authority") {
            m.operators.push_back({id, {}});
            op = static_cast<int>(m.operators.size()) - 1;
        } else if (name == "Line") {
            m.lines.push_back({id, {}, {}, {}, {}});
            line = static_cast<int>(m.lines.size()) - 1;
        } else if (name == "Route") {
            route_id_ = id;
        } else if (name == "JourneyPattern" || name == "ServiceJourneyPattern") {
            m.patterns.push_back({id, {}, {}, {}});
            pattern = static_cast<int>(m.patterns.size()) - 1;
        } else if (name == "StopPointInJourneyPattern" && pattern >= 0) {
            m.patterns[pattern].points.push_back({id, {}, order});
        } else if (name == "ScheduledStopPoint") {
            stop_id = id;
            m.stops.try_emplace(id, Stop{id, {}, 0, 0, false});
        } else if (name == "StopPlace" || name == "Quay") {
            place_id = id;
            m.places.try_emplace(id, Stop{id, {}, 0, 0, false});
        } else if (name == "PassengerStopAssignment" || name == "StopAssignment") {
            assign_ssp.clear(); assign_place.clear();
        } else if (name == "ServiceJourney" || name == "VehicleJourney" || name == "DatedVehicleJourney") {
            if (m.journeys.size() < kMaxJourneys) {
                m.journeys.push_back({id, {}, {}, {}, {}, {}, -1, {}});
                journey = static_cast<int>(m.journeys.size()) - 1;
            } else too_big = true;
        } else if (name == "TimetabledPassingTime" && journey >= 0 && passing_total < kMaxPassing) {
            m.journeys[journey].passing.push_back({{}, -1, -1, order, 0});
            ++passing_total;
        } else if (name == "DayType") {
            m.day_types.push_back(DayType{id, {}, {}, false});
            day_type = static_cast<int>(m.day_types.size()) - 1;
        } else if (name == "OperatingPeriod" || name == "UicOperatingPeriod") {
            m.periods.push_back({id, {}, {}});
            period = static_cast<int>(m.periods.size()) - 1;
        } else if (name == "DayTypeAssignment") {
            m.assignments.push_back({});
            assignment_ = static_cast<int>(m.assignments.size()) - 1;
        }
        // references (attribute ref=), by enclosing object
        if (!ref.empty()) {
            if (name == "OperatorRef" && line >= 0) m.lines[line].op = ref;
            else if (name == "LineRef" && journey >= 0) m.journeys[journey].line = ref;
            else if (name == "LineRef" && pattern >= 0) m.patterns[pattern].line = ref;
            else if (name == "LineRef" && !route_id_.empty()) m.route_line[route_id_] = ref;
            else if ((name == "JourneyPatternRef" || name == "ServiceJourneyPatternRef") && journey >= 0)
                m.journeys[journey].pattern = ref;
            else if (name == "RouteRef" && journey >= 0) m.journeys[journey].route = ref;
            else if (name == "RouteRef" && pattern >= 0) m.patterns[pattern].route = ref;
            else if (name == "DirectionRef" && journey >= 0) m.journeys[journey].direction = ref;
            else if (name == "ScheduledStopPointRef" && pattern >= 0 && !m.patterns[pattern].points.empty() &&
                     in("StopPointInJourneyPattern"))
                m.patterns[pattern].points.back().ssp = ref;
            else if (name == "ScheduledStopPointRef" && (in("PassengerStopAssignment") || in("StopAssignment")))
                assign_ssp = ref;
            else if ((name == "QuayRef" || name == "StopPlaceRef") &&
                     (in("PassengerStopAssignment") || in("StopAssignment")))
                assign_place = ref;
            else if ((name == "StopPointInJourneyPatternRef" || name == "ScheduledStopPointRef") && journey >= 0 &&
                     !m.journeys[journey].passing.empty() && in("TimetabledPassingTime"))
                m.journeys[journey].passing.back().point = ref;
            else if (name == "DayTypeRef" && journey >= 0 && m.journeys[journey].day_type.empty())
                m.journeys[journey].day_type = ref;
            else if (name == "DayTypeRef" && assignment_ >= 0) m.assignments[assignment_].day_type = ref;
            else if (name == "OperatingPeriodRef" && assignment_ >= 0) m.assignments[assignment_].period = ref;
        }
    }
    std::string route_id_;
    int assignment_ = -1;
    void close_element(const std::string& name, const std::string& value) {
        if (!value.empty()) {
            if (name == "Name" || name == "ShortName") {
                if (in("Operator") || in("Authority")) { if (op >= 0 && (m.operators[op].name.empty() || name == "Name")) m.operators[op].name = value; }
                else if (in("Line")) { if (line >= 0 && (m.lines[line].name.empty() || name == "Name")) m.lines[line].name = value; }
                else if (!stop_id.empty() && in("ScheduledStopPoint")) { if (m.stops[stop_id].name.empty()) m.stops[stop_id].name = value; }
                else if (!place_id.empty() && (in("StopPlace") || in("Quay"))) { if (m.places[place_id].name.empty()) m.places[place_id].name = value; }
                else if (day_type >= 0 && in("DayType") && m.day_types[day_type].name.empty()) m.day_types[day_type].name = value;
            } else if ((name == "PublicCode" || name == "PrivateCode") && line >= 0 && in("Line")) {
                if (m.lines[line].code.empty() || name == "PublicCode") m.lines[line].code = value;
            } else if (name == "TransportMode" && line >= 0 && in("Line")) m.lines[line].mode = lower_of(value);
            else if (name == "Latitude" || name == "Longitude") {
                Stop* s = nullptr;
                if (!stop_id.empty() && in("ScheduledStopPoint")) s = &m.stops[stop_id];
                else if (!place_id.empty() && (in("StopPlace") || in("Quay"))) s = &m.places[place_id];
                if (s) {
                    if (name == "Latitude") s->lat = std::strtod(value.c_str(), nullptr);
                    else s->lon = std::strtod(value.c_str(), nullptr);
                    s->has_xy = s->lat != 0 && s->lon != 0;
                }
            } else if (name == "DepartureTime" && journey >= 0) {
                if (in("TimetabledPassingTime") && !m.journeys[journey].passing.empty())
                    m.journeys[journey].passing.back().dep = time_seconds(value);
                else if (m.journeys[journey].departure < 0) m.journeys[journey].departure = time_seconds(value);
            } else if (name == "ArrivalTime" && journey >= 0 && in("TimetabledPassingTime") &&
                       !m.journeys[journey].passing.empty())
                m.journeys[journey].passing.back().arr = time_seconds(value);
            else if (name == "DayOffset" && journey >= 0 && in("TimetabledPassingTime") &&
                     !m.journeys[journey].passing.empty()) {
                // DayOffset may come before Arrival/DepartureTime in the XML:
                // store it and apply at conversion, never lose it.
                m.journeys[journey].passing.back().day_offset = std::atoi(value.c_str()) * 86400;
            } else if (name == "DaysOfWeek" && day_type >= 0) {
                auto& d = m.day_types[day_type];
                const std::string v = lower_of(value);
                const char* names[7] = {"monday", "tuesday", "wednesday", "thursday", "friday", "saturday", "sunday"};
                for (int i = 0; i < 7; ++i) d.days[i] = v.find(names[i]) != std::string::npos;
                if (v.find("everyday") != std::string::npos || v.find("all") != std::string::npos)
                    for (bool& x : d.days) x = true;
                if (v.find("weekday") != std::string::npos)
                    for (int i = 0; i < 5; ++i) d.days[i] = true;
                d.known = true;
            } else if (name == "FromDate" || name == "FromDateTime") {
                if (period >= 0 && in("OperatingPeriod")) m.periods[period].from = ymd(value);
                else if (m.valid_from.empty() || ymd(value) < m.valid_from) m.valid_from = ymd(value);
            } else if (name == "ToDate" || name == "ToDateTime") {
                if (period >= 0 && in("OperatingPeriod")) m.periods[period].to = ymd(value);
                else if (ymd(value) > m.valid_to) m.valid_to = ymd(value);
            } else if (name == "Date" && assignment_ >= 0 && in("DayTypeAssignment"))
                m.assignments[assignment_].date = ymd(value);
            else if (name == "IsAvailable" && assignment_ >= 0)
                m.assignments[assignment_].available = lower_of(value) != "false" && value != "0";
        }
        if (name == "Operator" || name == "Authority") op = -1;
        else if (name == "Line") line = -1;
        else if (name == "Route") route_id_.clear();
        else if (name == "JourneyPattern" || name == "ServiceJourneyPattern") pattern = -1;
        else if (name == "ScheduledStopPoint") stop_id.clear();
        else if (name == "StopPlace" || name == "Quay") place_id.clear();
        else if (name == "PassengerStopAssignment" || name == "StopAssignment") {
            if (!assign_ssp.empty() && !assign_place.empty()) m.assign[assign_ssp] = assign_place;
        } else if (name == "ServiceJourney" || name == "VehicleJourney" || name == "DatedVehicleJourney") journey = -1;
        else if (name == "DayType") day_type = -1;
        else if (name == "OperatingPeriod" || name == "UicOperatingPeriod") period = -1;
        else if (name == "DayTypeAssignment") assignment_ = -1;
    }
};

// Feed the parser from a plain .xml or a gzip .xml.gz, streaming.
bool read_netex(const fs::path& input, Parser& parser, std::uint64_t& xml_bytes, std::string& err) {
    std::ifstream in(input, std::ios::binary);
    if (!in) { err = "Non riesco a leggere il file NeTEx scaricato."; return false; }
    char magic[2]{};
    in.read(magic, 2);
    const bool gz = static_cast<unsigned char>(magic[0]) == 0x1f && static_cast<unsigned char>(magic[1]) == 0x8b;
    in.seekg(0);
    std::vector<char> chunk(1 << 20);
    if (!gz) {
        while (in) {
            in.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
            const auto n = static_cast<std::size_t>(in.gcount());
            xml_bytes += n;
            if (xml_bytes > kMaxXml) { err = "File NeTEx troppo grande da leggere (oltre 2 GB di XML)."; return false; }
            if (n) parser.feed(chunk.data(), n);
        }
        return true;
    }
    // gzip header, then raw deflate through miniz
    std::string head(10, 0);
    in.read(head.data(), 10);
    if (!in || static_cast<unsigned char>(head[0]) != 0x1f || static_cast<unsigned char>(head[1]) != 0x8b) {
        err = "File .gz NeTEx non valido (intestazione gzip mancante).";
        return false;
    }
    const unsigned flg = static_cast<unsigned char>(head[3]);
    if (flg & 0x04) { // FEXTRA
        char x[2]{}; in.read(x, 2);
        const int len = static_cast<unsigned char>(x[0]) | (static_cast<unsigned char>(x[1]) << 8);
        in.seekg(len, std::ios::cur);
    }
    if (flg & 0x08) { char c; while (in.get(c) && c) {} } // FNAME
    if (flg & 0x10) { char c; while (in.get(c) && c) {} } // FCOMMENT
    if (flg & 0x02) in.seekg(2, std::ios::cur);           // FHCRC
    mz_stream zs{};
    if (mz_inflateInit2(&zs, -MZ_DEFAULT_WINDOW_BITS) != MZ_OK) {
        err = "Non riesco ad aprire il NeTEx compresso (.gz).";
        return false;
    }
    std::vector<char> out(1 << 20);
    int status = MZ_OK;
    while (status == MZ_OK) {
        if (zs.avail_in == 0) {
            in.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
            zs.next_in = reinterpret_cast<const unsigned char*>(chunk.data());
            zs.avail_in = static_cast<unsigned int>(in.gcount());
            if (zs.avail_in == 0) break;
        }
        zs.next_out = reinterpret_cast<unsigned char*>(out.data());
        zs.avail_out = static_cast<unsigned int>(out.size());
        status = mz_inflate(&zs, MZ_NO_FLUSH);
        const std::size_t produced = out.size() - zs.avail_out;
        xml_bytes += produced;
        if (xml_bytes > kMaxXml) {
            mz_inflateEnd(&zs);
            err = "File NeTEx troppo grande da leggere (oltre 2 GB di XML decompresso).";
            return false;
        }
        if (produced) parser.feed(out.data(), produced);
    }
    mz_inflateEnd(&zs);
    if (status != MZ_STREAM_END && status != MZ_OK && status != MZ_BUF_ERROR) {
        err = "File .gz NeTEx corrotto o troncato: decompressione non riuscita.";
        return false;
    }
    return true;
}

int route_type(const std::string& mode) {
    if (mode == "tram") return 0;
    if (mode == "metro") return 1;
    if (mode == "rail" || mode == "train") return 2;
    if (mode == "ferry" || mode == "water") return 4;
    return 3; // bus/coach and unknown
}

} // namespace

NetexPreview convert_netex_file(const fs::path& input, const fs::path& gtfs_out) {
    NetexPreview out;
    Parser parser;
    if (!read_netex(input, parser, out.xml_bytes, out.error)) return out;
    Model& m = parser.m;
    if (!m.saw_netex || (m.lines.empty() && m.journeys.empty())) {
        out.error = "Il file non sembra un NeTEx con linee e corse (PublicationDelivery/ServiceFrame non trovati).";
        return out;
    }
    if (parser.too_big) out.notes = "File enorme: corse oltre il limite di sicurezza non importate. ";
    // resolve pattern points and stop coordinates through assignments
    std::unordered_map<std::string, const Pattern*> pattern_by_id;
    std::unordered_map<std::string, std::string> point_ssp;
    for (auto& p : m.patterns) {
        if (p.line.empty() && !p.route.empty()) p.line = m.route_line[p.route];
        std::stable_sort(p.points.begin(), p.points.end(),
                  [](const PatternPoint& a, const PatternPoint& b) { return a.order < b.order; });
        pattern_by_id[p.id] = &p;
        for (const auto& pt : p.points)
            if (!pt.id.empty() && !pt.ssp.empty()) point_ssp[pt.id] = pt.ssp;
    }
    const auto stop_of = [&](const std::string& ssp) -> Stop {
        Stop s{ssp, {}, 0, 0, false};
        if (const auto it = m.stops.find(ssp); it != m.stops.end()) s = it->second;
        if (const auto a = m.assign.find(ssp); a != m.assign.end())
            if (const auto p = m.places.find(a->second); p != m.places.end()) {
                if (s.name.empty()) s.name = p->second.name;
                if (!s.has_xy && p->second.has_xy) { s.lat = p->second.lat; s.lon = p->second.lon; s.has_xy = true; }
            }
        if (s.name.empty()) s.name = ssp;
        return s;
    };

    // Pavia fix (Ovi 2026-12-29, tutta Pavia): NeTEx refs and ids often differ
    // only by version/prefix (IT:AGI:Line:175: vs ...:175:1, ref without the
    // version). Exact lookup lost whole towns of journeys, leaving routes in
    // routes.txt with no trips -> preview said the line was no longer in its
    // company's file. Resolve exact first, then by the id's tail segments.
    const auto tail_of = [](const std::string& id) {
        std::string t = id;
        while (!t.empty() && t.back() == ':') t.pop_back();
        const auto c = t.rfind(':');
        return c == std::string::npos ? t : t.substr(c + 1);
    };
    const auto canon = [&](const std::set<std::string>& ids, const std::string& ref) -> std::string {
        if (ref.empty() || ids.count(ref)) return ref;
        const std::string tail = tail_of(ref);
        std::string found;
        for (const auto& id : ids) {
            if (tail_of(id) != tail) continue;
            if (!found.empty() && found != id) return ref; // ambiguous tail: keep exact-only
            found = id;
        }
        return found.empty() ? ref : found;
    };
    // calendar bounds
    std::string from = m.valid_from, to = m.valid_to;
    for (const auto& p : m.periods) {
        if (!p.from.empty() && (from.empty() || p.from < from)) from = p.from;
        if (!p.to.empty() && p.to > to) to = p.to;
    }
    bool default_calendar = false;
    if (from.empty() || to.empty() || to < from) {
        from = "20260101"; to = "20261231"; default_calendar = true;
    }
    out.period = dmy(from) + " - " + dmy(to);
    // build GTFS tables in memory (text; regional files stay manageable)
    std::string agency = "agency_id,agency_name,agency_url,agency_timezone,agency_lang\n";
    std::set<std::string> agency_ids;
    for (const auto& op : m.operators) {
        if (op.id.empty() || !agency_ids.insert(op.id).second) continue;
        agency += csv_cell(op.id) + "," + csv_cell(op.name.empty() ? op.id : op.name) + ",,Europe/Rome,it\n";
        if (out.operators < 4) out.agency += (out.agency.empty() ? "" : ", ") + (op.name.empty() ? op.id : op.name);
        ++out.operators;
    }
    if (out.operators == 0) {
        agency_ids.insert("netex");
        agency += "netex,Operatore NeTEx,,Europe/Rome,it\n";
        out.agency = "Operatore NeTEx (non dichiarato nel file)";
        out.operators = 1;
    } else if (out.operators > 4) out.agency += " e altri " + std::to_string(out.operators - 4) + " operatori";
    std::string routes = "route_id,agency_id,route_short_name,route_long_name,route_type\n";
    std::map<std::string, std::string> route_rows; // line id -> routes.txt row (emitted only with trips)
    std::map<std::string, std::string> route_labels;
    std::set<std::string> line_ids;
    for (const auto& l : m.lines) {
        if (l.id.empty() || !line_ids.insert(l.id).second) continue;
        std::string op = canon(agency_ids, l.op);
        if (!agency_ids.count(op)) op.clear();
        if (op.empty()) op = *agency_ids.begin();
        route_rows[l.id] = csv_cell(l.id) + "," + csv_cell(op) + "," + csv_cell(l.code) + "," + csv_cell(l.name) + "," +
                           std::to_string(route_type(l.mode)) + "\n";
        route_labels[l.id] = l.code.empty() ? l.name : l.code + (l.name.empty() ? "" : " - " + l.name);
    }
    std::string stops = "stop_id,stop_name,stop_lat,stop_lon\n";
    std::set<std::string> stop_ids;
    const auto add_stop = [&](const std::string& ssp) {
        if (ssp.empty() || !stop_ids.insert(ssp).second) return;
        const Stop s = stop_of(ssp);
        char xy[64];
        std::snprintf(xy, sizeof(xy), "%.6f,%.6f", s.lat, s.lon);
        stops += csv_cell(ssp) + "," + csv_cell(s.name) + "," + xy + "\n";
        ++out.stops;
    };
    for (const auto& [id, s] : m.stops) { (void)s; add_stop(id); }
    std::string calendar = "service_id,monday,tuesday,wednesday,thursday,friday,saturday,sunday,start_date,end_date\n";
    std::set<std::string> service_ids;
    std::unordered_map<std::string, const Period*> period_by_id0;
    for (const auto& pp : m.periods) period_by_id0[pp.id] = &pp;
    for (const auto& d : m.day_types) {
        if (d.id.empty() || !service_ids.insert(d.id).second) continue;
        bool days[7] = {d.days[0], d.days[1], d.days[2], d.days[3], d.days[4], d.days[5], d.days[6]};
        bool known = d.known;
        if (!known) { // Italian day-type names: feriale/scolastico, sabato, festivo/domenica
            const std::string n = lower_of(d.name + " " + d.id);
            if (n.find("ferial") != std::string::npos || n.find("scolastic") != std::string::npos ||
                n.find("weekday") != std::string::npos) {
                for (int i = 0; i < 7; ++i) days[i] = i < 5;
                known = true;
            } else if (n.find("sabato") != std::string::npos || n.find("saturday") != std::string::npos) {
                for (int i = 0; i < 7; ++i) days[i] = i == 5;
                known = true;
            } else if (n.find("festiv") != std::string::npos || n.find("domenica") != std::string::npos ||
                       n.find("sunday") != std::string::npos) {
                for (int i = 0; i < 7; ++i) days[i] = i == 6;
                known = true;
            }
        }
        std::string dfrom = from, dto = to; // narrower OperatingPeriod assignment bounds
        for (const auto& a : m.assignments) {
            if (canon(std::set<std::string>{d.id}, a.day_type) != d.id) continue;
            const auto it = period_by_id0.find(a.period);
            if (it == period_by_id0.end()) continue;
            if (!it->second->from.empty() && it->second->from > dfrom) dfrom = it->second->from;
            if (!it->second->to.empty() && it->second->to < dto) dto = it->second->to;
        }
        if (dto < dfrom) dfrom = from, dto = to;
        calendar += csv_cell(d.id);
        for (bool x : days) calendar += (!known || x) ? ",1" : ",0"; // unknown days: daily, noted below
        calendar += "," + dfrom + "," + dto + "\n";
    }
    if (service_ids.empty()) {
        calendar += "netex_daily,1,1,1,1,1,1,1," + from + "," + to + "\n";
        service_ids.insert("netex_daily");
        default_calendar = true;
    }
    std::unordered_map<std::string, const Period*> period_by_id;
    for (const auto& p : m.periods) period_by_id[p.id] = &p;
    std::string calendar_dates = "service_id,date,exception_type\n";
    for (const auto& a : m.assignments) {
        const std::string dt = canon(service_ids, a.day_type);
        if (dt.empty() || !service_ids.count(dt)) continue;
        if (!a.date.empty())
            calendar_dates += csv_cell(dt) + "," + a.date + (a.available ? ",1\n" : ",2\n");
    }
    std::string trips = "route_id,service_id,trip_id,trip_headsign,direction_id\n";
    std::string stop_times = "trip_id,arrival_time,departure_time,stop_id,stop_sequence\n";
    std::set<std::string> trip_ids;
    std::map<std::string, std::pair<std::string, std::string>> termini; // line -> first termini pair seen
    int skipped = 0;
    std::unordered_map<std::string, std::string> point_ssp_tail;
    for (const auto& [pid, pssp] : point_ssp) point_ssp_tail.emplace(tail_of(pid), pssp);
    std::set<std::string> pattern_ids, route_ids_all;
    for (const auto& pp : m.patterns) pattern_ids.insert(pp.id);
    for (const auto& [rid, lid] : m.route_line) route_ids_all.insert(rid);
    std::map<std::string, std::map<std::string, int>> dir_seen; // line -> DirectionRef -> 0/1
    std::set<std::string> lines_with_trips;
    for (const auto& j : m.journeys) {
        std::string line = canon(line_ids, j.line);
        const Pattern* pattern = nullptr;
        if (const auto it = pattern_by_id.find(canon(pattern_ids, j.pattern)); it != pattern_by_id.end()) pattern = it->second;
        if (!line_ids.count(line) && pattern) line = canon(line_ids, pattern->line);
        if (!line_ids.count(line) && pattern && !pattern->route.empty())
            line = canon(line_ids, m.route_line[canon(route_ids_all, pattern->route)]);
        if (!line_ids.count(line) && !j.route.empty())
            line = canon(line_ids, m.route_line[canon(route_ids_all, j.route)]);
        if (line.empty() || !line_ids.count(line) || j.id.empty()) { ++skipped; continue; }
        std::string trip_id = j.id; // repeated journey id (versions): keep both, unique GTFS id
        for (int n = 2; !trip_ids.insert(trip_id).second; ++n) trip_id = j.id + "#" + std::to_string(n);
        // passing times, or pattern points shifted from the journey departure
        std::vector<std::pair<std::string, std::pair<int, int>>> seq; // ssp, arr/dep
        if (!j.passing.empty()) {
            std::vector<Passing> passing = j.passing;
            std::stable_sort(passing.begin(), passing.end(),
                      [](const Passing& a, const Passing& b) { return a.order < b.order; });
            for (const auto& p : passing) {
                std::string ssp = p.point;
                if (const auto it = point_ssp.find(ssp); it != point_ssp.end()) ssp = it->second;
                else if (const auto it = point_ssp_tail.find(tail_of(ssp)); it != point_ssp_tail.end()) ssp = it->second;
                const int arr = p.arr >= 0 ? p.arr + p.day_offset : -1;
                const int dep = p.dep >= 0 ? p.dep + p.day_offset : -1;
                if (!ssp.empty()) seq.push_back({ssp, {arr, dep}});
            }
        } else if (pattern && j.departure >= 0) {
            for (const auto& pt : pattern->points)
                if (!pt.ssp.empty()) seq.push_back({pt.ssp, {j.departure, j.departure}});
        }
        if (seq.size() < 2) { ++skipped; continue; }
        const std::string svc = canon(service_ids, j.day_type);
        const std::string service = service_ids.count(svc) ? svc : *service_ids.begin();
        std::string headsign;
        if (const Stop last = stop_of(seq.back().first); !last.name.empty()) headsign = last.name;
        // Direction: explicit DirectionRef wins (inbound/return = 1);
        // otherwise the reverse termini pair of the same line is direction 1,
        // so andata/ritorno both reach the preview instead of one pattern.
        const std::string dir_ref = lower_of(j.direction);
        int direction = (dir_ref.find("inbound") != std::string::npos || dir_ref.find("return") != std::string::npos ||
                         dir_ref.find("ritorno") != std::string::npos) ? 1 : 0;
        if (!dir_ref.empty() && dir_ref.find("outbound") == std::string::npos &&
            dir_ref.find("andata") == std::string::npos && direction == 0) {
            // opaque DirectionRef ids (Pavia: ...:Direction:1 / :2): first seen
            // of the line is 0, the other is 1, consistently.
            auto& seen = dir_seen[line];
            const auto it = seen.find(dir_ref);
            if (it != seen.end()) direction = it->second;
            else direction = seen[dir_ref] = seen.empty() ? 0 : 1;
        }
        if (direction == 0 && dir_ref.empty()) {
            const auto ends = std::pair<std::string, std::string>{seq.front().first, seq.back().first};
            const auto it = termini.find(line);
            if (it == termini.end()) termini[line] = ends;
            else if (it->second.first == ends.second && it->second.second == ends.first && ends.first != ends.second) direction = 1;
        }
        trips += csv_cell(line) + "," + csv_cell(service) + "," + csv_cell(trip_id) + "," + csv_cell(headsign) + "," + std::to_string(direction) + "\n";
        int last_time = j.departure >= 0 ? j.departure : 0;
        for (std::size_t i = 0; i < seq.size(); ++i) {
            add_stop(seq[i].first);
            int arr = seq[i].second.first, dep = seq[i].second.second;
            if (arr < 0) arr = dep >= 0 ? dep : last_time;
            if (dep < 0) dep = arr;
            if (arr < last_time && i > 0) arr = last_time; // keep times monotonic for the finder
            if (dep < arr) dep = arr;
            last_time = dep;
            stop_times += csv_cell(trip_id) + "," + gtfs_time(arr) + "," + gtfs_time(dep) + "," +
                          csv_cell(seq[i].first) + "," + std::to_string(i + 1) + "\n";
        }
        ++out.trips;
        lines_with_trips.insert(line);
    }
    for (const auto& [lid, row] : route_rows) {
        if (!lines_with_trips.count(lid)) continue; // phantom line: no journeys, never list it
        routes += row;
        ++out.routes;
        if (!route_labels[lid].empty() && out.sample_routes.size() < 12) out.sample_routes.push_back(route_labels[lid]);
    }
    if (route_rows.size() > lines_with_trips.size())
        out.notes += std::to_string(route_rows.size() - lines_with_trips.size()) +
                     " linee senza corse nel NeTEx non elencate. ";
    if (out.routes == 0 || out.trips == 0 || out.stops == 0) {
        out.error = "NeTEx letto, ma senza linee/corse/fermate convertibili (profilo diverso o file incompleto).";
        return out;
    }
    if (skipped) out.notes += std::to_string(skipped) + " corse senza linea o orari saltate. ";
    if (default_calendar || std::any_of(m.day_types.begin(), m.day_types.end(), [](const DayType& d) { return !d.known; })) out.notes += "Calendario non completo nel NeTEx: periodo predefinito usato, verifica le date. ";
    out.notes += "Convertito in GTFS interno senza tracciati (shapes): percorso da fermata a fermata.";
    const std::string feed_info =
        "feed_publisher_name,feed_publisher_url,feed_lang,feed_start_date,feed_end_date\n"
        "Feditor Renew (conversione NeTEx),,it," + from + "," + to + "\n";
    // write the GTFS zip atomically through miniz (heap, then file)
    mz_zip_archive zip{};
    if (!mz_zip_writer_init_heap(&zip, 0, 1 << 20)) {
        out.error = "Non riesco a creare il GTFS interno dalla conversione NeTEx.";
        return out;
    }
    const std::pair<const char*, const std::string*> files[] = {
        {"agency.txt", &agency}, {"routes.txt", &routes}, {"stops.txt", &stops},
        {"trips.txt", &trips},   {"stop_times.txt", &stop_times}, {"calendar.txt", &calendar},
        {"calendar_dates.txt", &calendar_dates}, {"feed_info.txt", &feed_info},
    };
    bool ok = true;
    for (const auto& [name, body] : files)
        ok = ok && mz_zip_writer_add_mem(&zip, name, body->data(), body->size(), 6);
    void* heap = nullptr;
    std::size_t heap_size = 0;
    ok = ok && mz_zip_writer_finalize_heap_archive(&zip, &heap, &heap_size);
    if (ok) {
        std::error_code ec;
        fs::create_directories(gtfs_out.parent_path(), ec);
        fs::path part = gtfs_out;
        part += ".part";
        std::ofstream f(part, std::ios::binary);
        f.write(static_cast<const char*>(heap), static_cast<std::streamsize>(heap_size));
        f.close();
        fs::remove(gtfs_out, ec);
        fs::rename(part, gtfs_out, ec);
        ok = !ec && fs::exists(gtfs_out, ec);
    }
    mz_zip_writer_end(&zip);
    if (!ok) {
        out.error = "Non riesco a salvare il GTFS interno convertito dal NeTEx.";
        return out;
    }
    out.gtfs_zip = gtfs_out;
    return out;
}

} // namespace omsi::routegen
