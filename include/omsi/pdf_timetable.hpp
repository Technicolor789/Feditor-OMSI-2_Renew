#pragma once
// PDF timetable facts (Renew, Ovi 2026-12-30): a timetable PDF, historic
// or modern, is only proof for the years its PRINTED service period
// covers. This header parses that period, the operator and the
// timetable rows out of the text extracted inside Feditor, so import
// can say honestly: green (period covers the chosen year), yellow
// (no printed period found: snapshot/filename alone proves nothing),
// red (printed period exists and does not cover the year: never
// relabelled). Pure text in, facts out: unit-testable without a PDF.
#include <cctype>
#include <string>
#include <utility>
#include <vector>

namespace omsi::pdf_tt {

struct Date { int y = 0, m = 0, d = 0; };
struct Period {
    bool found = false;
    bool anomaly = false; // end before start as printed (Lazzi 2005): kept, not swapped
    Date from, to;
    std::string raw;      // as printed, for the UI/sidecar
};
struct Row {
    std::string text;                 // stop/line text before the times
    std::vector<std::string> times;   // HH:MM in printed order
};
struct Facts {
    Period period;
    std::string operator_name;        // "" when not recognised in the text
    std::vector<Row> rows;            // lines carrying >= 2 times
    std::vector<std::string> times;   // every HH:MM, printed order, deduped
};

inline std::string lower_ascii(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
inline bool is_digit(char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }

// PDF text extraction splits words/digits with spaces ("01 / 09 / 2005",
// "05 . 55", "in vigore dal 14 / 11 / 2005"). Rejoin digit-punct-digit
// and letter runs around slashes so dates/times parse as printed.
inline std::string normalize(const std::string& in) {
    std::string s;
    s.reserve(in.size());
    for (std::size_t i = 0; i < in.size(); ++i) {
        if (in[i] == ' ' && i > 0 && i + 1 < in.size()) {
            const char a = in[i - 1], b = in[i + 1];
            const bool join = (is_digit(a) && (b == '/' || b == '.' || b == ':' || b == '-')) ||
                              ((a == '/' || a == '.' || a == ':') && is_digit(b));
            if (join) continue;
        }
        s += in[i];
    }
    return s;
}

inline int month_of(const std::string& w) {
    static const char* names[] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno",
                                  "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
    for (int i = 0; i < 12; ++i) if (w == names[i]) return i + 1;
    return 0;
}
inline bool valid_date(Date d) {
    if (d.y < 1900 || d.y > 2100 || d.m < 1 || d.m > 12 || d.d < 1) return false;
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int max_day = days[d.m - 1];
    if (d.m == 2 && ((d.y % 4 == 0 && d.y % 100 != 0) || d.y % 400 == 0)) max_day = 29;
    return d.d <= max_day; // 31/02 is not a printed service date
}
inline long date_key(Date d) { return d.y * 372L + d.m * 31L + d.d; }

// All dates in the text: 14/11/2005, 1.9.2005, 30-06-2006,
// "14 novembre 2005", "settembre 2005" (day = 1, marked by raw text).
inline std::vector<std::pair<Date, std::string>> find_dates(const std::string& text) {
    const std::string s = normalize(text);
    const std::string low = lower_ascii(s);
    std::vector<std::pair<Date, std::string>> out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (!is_digit(s[i])) continue;
        std::size_t j = i;
        int n1 = 0; while (j < s.size() && is_digit(s[j]) && j - i < 2) n1 = n1 * 10 + (s[j++] - '0');
        if (j < s.size() && (s[j] == '/' || s[j] == '.' || s[j] == '-') && j + 1 < s.size() && is_digit(s[j + 1])) {
            const char sep = s[j++];
            std::size_t k = j; int n2 = 0;
            while (k < s.size() && is_digit(s[k]) && k - j < 2) n2 = n2 * 10 + (s[k++] - '0');
            if (k < s.size() && s[k] == sep && k + 4 < s.size() + 1 && k + 1 < s.size() && is_digit(s[k + 1])) {
                std::size_t e = k + 1; int y = 0;
                while (e < s.size() && is_digit(s[e]) && e - k <= 4) y = y * 10 + (s[e++] - '0');
                if (e - k == 5) { // exactly 4 year digits
                    Date d{y, n2, n1};
                    if (valid_date(d)) { out.push_back({d, s.substr(i, e - i)}); i = e - 1; continue; }
                }
            }
        }
        // "14 novembre 2005"
        if (j < s.size() && s[j] == ' ') {
            std::size_t k = j + 1; std::string w;
            while (k < s.size() && std::isalpha(static_cast<unsigned char>(low[k]))) w += low[k++];
            const int m = month_of(w);
            if (m && k + 5 <= s.size() && s[k] == ' ') {
                int y = 0; bool ok = true;
                for (int t = 1; t <= 4; ++t) { if (!is_digit(s[k + t])) ok = false; else y = y * 10 + (s[k + t] - '0'); }
                Date d{y, m, n1};
                if (ok && valid_date(d)) { out.push_back({d, s.substr(i, k + 5 - i)}); i = k + 4; continue; }
            }
        }
        i = j > i ? j - 1 : i;
    }
    return out;
}

// Printed service period: prefer a date pair near validity words
// (in vigore / validita / dal ... al ... / servizio), else the first
// pair of dates that reads as a range, else a single "dal" date.
inline Period printed_period(const std::string& text) {
    const std::string low = lower_ascii(normalize(text));
    const auto dates = find_dates(text);
    Period p;
    if (dates.empty()) return p;
    auto near_validity = [&](std::size_t pos) {
        const std::size_t a = pos > 120 ? pos - 120 : 0;
        const std::string win = low.substr(a, 240);
        return win.find("vigore") != std::string::npos || win.find("valid") != std::string::npos ||
               win.find("servizio") != std::string::npos || win.find("dal ") != std::string::npos;
    };
    // find each date's position again in normalized text for the window test
    std::vector<std::size_t> pos;
    for (const auto& [d, raw] : dates) {
        std::size_t at = low.find(lower_ascii(raw), pos.empty() ? 0 : pos.back() + 1);
        pos.push_back(at == std::string::npos ? 0 : at);
    }
    for (std::size_t i = 0; i + 1 < dates.size(); ++i) {
        if (!near_validity(pos[i])) continue;
        p.found = true; p.from = dates[i].first; p.to = dates[i + 1].first;
        p.raw = dates[i].second + " al " + dates[i + 1].second;
        p.anomaly = date_key(p.to) < date_key(p.from);
        return p;
    }
    // Two unrelated dates in the text are NOT a service period, and a
    // lone date is not "dal ..." unless validity words sit next to it:
    // yellow (proves nothing) beats a false green.
    if (near_validity(pos[0])) {
        p.found = true; p.from = p.to = dates[0].first; p.raw = "dal " + dates[0].second;
    }
    return p;
}

// Green only when the printed period covers the year. An anomalous
// printed range (end before start, both in the same year, Lazzi
// 14/11/2005 al 30/6/2005) still proves that year and is flagged,
// never silently swapped.
inline bool period_covers_year(const Period& p, int year) {
    if (!p.found) return false;
    if (p.anomaly) return year == p.from.y || year == p.to.y;
    return year >= p.from.y && year <= p.to.y;
}
enum class YearVerdict { Green, Yellow, Red };
inline YearVerdict verdict_for_year(const Period& p, int year) {
    if (!p.found) return YearVerdict::Yellow; // no printed period: proves nothing
    return period_covers_year(p, year) ? YearVerdict::Green : YearVerdict::Red;
}

inline std::string detect_operator(const std::string& text) {
    const std::string low = lower_ascii(text);
    struct Op { const char* key; const char* name; };
    static const Op ops[] = {
        {"autolinee toscane", "Autolinee Toscane"}, {"ctt nord", "CTT Nord"},
        {"vaibus", "VaiBus"}, {"lazzi", "Lazzi"}, {"clap", "CLAP"},
        {"ataf", "ATAF"}, {"blubus", "BluBus/COPIT"}, {"copit", "BluBus/COPIT"},
        {"tiemme", "Tiemme"}, {"etruria", "Etruria Mobilita"}, {"sitabus", "SITA"},
        {"sita", "SITA"}, {"piubus", "PiuBus"}, {"autoguidovie", "Autoguidovie"},
        {"star mobility", "STAR Mobility"}, {"trenord", "Trenord"}, {"atm", "ATM"},
    };
    std::string best; std::size_t best_at = std::string::npos;
    auto word_at = [&](const char* key) {
        const std::string k = key;
        for (std::size_t at = low.find(k); at != std::string::npos; at = low.find(k, at + 1)) {
            const bool left = at == 0 || !std::isalnum(static_cast<unsigned char>(low[at - 1]));
            const std::size_t e = at + k.size();
            const bool right = e >= low.size() || !std::isalnum(static_cast<unsigned char>(low[e]));
            if (left && right) return at; // "visita"/"atmosfera" are not SITA/ATM
        }
        return std::string::npos;
    };
    for (const Op& op : ops) {
        const std::size_t at = word_at(op.key);
        if (at != std::string::npos && at < best_at) { best_at = at; best = op.name; }
    }
    return best;
}

inline std::vector<std::string> times_in(const std::string& line) {
    const std::string s = normalize(line);
    std::vector<std::string> out;
    for (std::size_t i = 0; i + 4 < s.size(); ++i) {
        if (!is_digit(s[i]) || !is_digit(s[i + 1]) || (s[i + 2] != ':' && s[i + 2] != '.') ||
            !is_digit(s[i + 3]) || !is_digit(s[i + 4])) continue;
        const int hh = (s[i] - '0') * 10 + (s[i + 1] - '0');
        const int mm = (s[i + 3] - '0') * 10 + (s[i + 4] - '0');
        const bool bounded = (i == 0 || !is_digit(s[i - 1])) && (i + 5 >= s.size() || !is_digit(s[i + 5])) &&
                             !(s[i + 2] == '.' && i + 6 < s.size() && (s[i + 5] == '.' || s[i + 5] == '/') && is_digit(s[i + 6])); // 14.11.2005 is a date, not 14:11
        if (bounded && hh <= 29 && mm <= 59) {
            std::string t = s.substr(i, 5); t[2] = ':';
            out.push_back(t);
            i += 4;
        }
    }
    return out;
}

inline Facts parse(const std::string& text) {
    Facts f;
    f.period = printed_period(text);
    f.operator_name = detect_operator(text);
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t nl = text.find('\n', start);
        const std::string line = text.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        const auto times = times_in(line);
        for (const auto& t : times) {
            bool seen = false;
            for (const auto& x : f.times) seen = seen || x == t;
            if (!seen) f.times.push_back(t);
        }
        if (times.size() >= 2 && f.rows.size() < 400) {
            Row r;
            r.times = times;
            const std::string norm = normalize(line);
            const std::size_t at = norm.find(times[0].substr(0, 2));
            r.text = at == std::string::npos ? norm : norm.substr(0, at);
            while (!r.text.empty() && std::isspace(static_cast<unsigned char>(r.text.back()))) r.text.pop_back();
            if (r.text.size() > 160) r.text = r.text.substr(0, 160);
            f.rows.push_back(std::move(r));
        }
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return f;
}

} // namespace omsi::pdf_tt
