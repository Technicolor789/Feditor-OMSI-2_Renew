#include "omsi/http_client.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winhttp.h>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

#pragma comment(lib, "winhttp.lib")

namespace omsi::http {
namespace {

std::wstring utf8_to_wide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return {};
    std::wstring out(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), out.data(), n);
    return out;
}

std::string wide_to_utf8(const std::wstring& s) {
    if (s.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string out(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), out.data(), n, nullptr, nullptr);
    return out;
}

bool crack_url(const std::wstring& url, std::wstring& host, std::wstring& path, INTERNET_PORT& port,
               bool& secure) {
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    // Heap only. Leave ExtraInfo NULL so ?query stays inside UrlPath (separate ExtraInfo
    // left dw*Length stale → std::string::append "string too long" on DEM batches).
    std::vector<wchar_t> host_buf(256);
    std::vector<wchar_t> path_buf((std::max)(url.size() + 64u, static_cast<std::size_t>(4096)));
    uc.lpszHostName = host_buf.data();
    uc.dwHostNameLength = static_cast<DWORD>(host_buf.size());
    uc.lpszUrlPath = path_buf.data();
    uc.dwUrlPathLength = static_cast<DWORD>(path_buf.size());
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) return false;
    if (uc.dwHostNameLength >= host_buf.size() || uc.dwUrlPathLength >= path_buf.size()) return false;
    host.assign(host_buf.data(), uc.dwHostNameLength);
    path.assign(path_buf.data(), uc.dwUrlPathLength);
    port = uc.nPort;
    secure = (uc.nScheme == INTERNET_SCHEME_HTTPS);
    return true;
}

HINTERNET shared_session(bool slow) {
    // slow: large files (DEM ranges of ~14 MiB, GTFS .zip) need a longer receive window and arrive as they are
    static std::mutex mx;
    static HINTERNET ses[2]{};
    std::lock_guard lk(mx);
    HINTERNET& s = ses[slow ? 1 : 0];
    if (s) return s;
    s = WinHttpOpen(L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) omsi-f4-engine/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) return nullptr;
    // File downloads (slow) get a long receive window: a catalogue that
    // generates the NeTEx .gz on the fly (CCISS) may pause between chunks,
    // and a receive timeout must not look like a finished file.
    WinHttpSetTimeouts(s, slow ? 15000 : 8000, slow ? 15000 : 8000, slow ? 60000 : 15000, slow ? 300000 : 30000);
    // S3 / modern APIs need TLS 1.2+ (WinHTTP default can omit it on older stacks).
    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
#ifdef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3
    protocols |= WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3;
#endif
    WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
#ifdef WINHTTP_OPTION_ENABLE_HTTP_PROTOCOL
    // HTTP/2 only for the small fast answers. Big file downloads stay on
    // HTTP/1.1, where Range resume is plain and a reset stream cannot be
    // mistaken for a complete body (Autoguidovie NeTEx truncated at 2.1 MB
    // of 11.6 MB while the browser got the whole file).
    if (!slow) {
        DWORD h2 = WINHTTP_PROTOCOL_FLAG_HTTP2;
        WinHttpSetOption(s, WINHTTP_OPTION_ENABLE_HTTP_PROTOCOL, &h2, sizeof(h2));
    }
#endif
    if (!slow) {
        DWORD zip = WINHTTP_DECOMPRESSION_FLAG_GZIP | WINHTTP_DECOMPRESSION_FLAG_DEFLATE;
        WinHttpSetOption(s, WINHTTP_OPTION_DECOMPRESSION, &zip, sizeof(zip));
    } else {
        // No transport decompression for files: the bytes on disk must be
        // the entity bytes, or Range resume would splice a decompressed
        // head onto an encoded tail. Identity is also asked for explicitly
        // in request() below.
        DWORD zip = 0;
        WinHttpSetOption(s, WINHTTP_OPTION_DECOMPRESSION, &zip, sizeof(zip));
    }
    return s;
}

// How fast it comes down: the bytes over the time something was on its way, a minute of it at most (older ones fade)
struct NetMeter {
    std::mutex mu;
    std::chrono::steady_clock::time_point counted; // (up to here: what overlaps is one stretch)
    double bytes = 0, seconds = 0;
};
NetMeter& net_meter() {
    static NetMeter m;
    return m;
}
struct Metered {
    std::chrono::steady_clock::time_point from = std::chrono::steady_clock::now();
    std::uint64_t bytes = 0;
    void answered() { // (a server that thinks for seconds says nothing of the line)
        const auto now = std::chrono::steady_clock::now();
        if (now - from > std::chrono::seconds(2)) from = now;
    }
    Metered() = default;
    ~Metered() {
        if (!bytes) return;
        auto& m = net_meter();
        std::lock_guard lk(m.mu);
        const auto now = std::chrono::steady_clock::now();
        const auto start = from > m.counted ? from : m.counted;
        m.bytes += static_cast<double>(bytes);
        m.seconds += std::chrono::duration<double>(now - start).count();
        m.counted = now;
        if (m.seconds > 60) m.bytes *= 30 / m.seconds, m.seconds = 30;
    }
    Metered(const Metered&) = delete;
    Metered& operator=(const Metered&) = delete;
};

HttpResponse request(const std::wstring& method, const std::wstring& url, const std::string* json_body,
                     const std::wstring* extra_headers = nullptr, std::ofstream* to_file = nullptr,
                     const std::function<bool(std::uint64_t, std::uint64_t)>* progress = nullptr,
                     const std::filesystem::path* part_path = nullptr, std::uint64_t file_offset = 0) {
    HttpResponse out{};
    std::wstring host, path;
    INTERNET_PORT port = 0;
    bool secure = true;
    if (!crack_url(url, host, path, port, secure)) {
        out.error = "invalid url";
        return out;
    }

    // One session for the whole program: its connections stay open, so the hundreds of small pictures of a map do not
    // greet the server (DNS, TCP, TLS) one by one, and big answers come compressed.
    const bool dem_range = extra_headers && extra_headers->find(L"Range:") != std::wstring::npos;
    HINTERNET session = shared_session(dem_range || to_file);
    if (!session) {
        out.error = "WinHttpOpen failed";
        return out;
    }

    HINTERNET connect = WinHttpConnect(session, host.c_str(), port, 0);
    if (!connect) {
        out.error = "WinHttpConnect failed";
        return out;
    }

    DWORD flags = secure ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET req = WinHttpOpenRequest(connect, method.c_str(), path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                       WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!req) {
        WinHttpCloseHandle(connect);
        out.error = "WinHttpOpenRequest failed";
        return out;
    }

    std::wstring hdr_owned;
    if (json_body && (!extra_headers || extra_headers->find(L"Content-Type:") == std::wstring::npos))
        hdr_owned = L"Content-Type: application/json\r\n";
    if (to_file && (!extra_headers || extra_headers->find(L"Accept-Encoding:") == std::wstring::npos))
        hdr_owned += L"Accept-Encoding: identity\r\n"; // resumable entity bytes, see shared_session
    if (extra_headers && !extra_headers->empty()) hdr_owned += *extra_headers;
    LPCWSTR headers = hdr_owned.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : hdr_owned.c_str();
    const DWORD hdr_len = hdr_owned.empty() ? 0 : static_cast<DWORD>(-1);

    const void* body_ptr = json_body ? json_body->data() : WINHTTP_NO_REQUEST_DATA;
    const DWORD body_len = json_body ? static_cast<DWORD>(json_body->size()) : 0;

    Metered meter;
    if (!WinHttpSendRequest(req, headers, hdr_len, const_cast<void*>(body_ptr), body_len, body_len, 0)) {
        WinHttpCloseHandle(req);
        WinHttpCloseHandle(connect);
        out.error = "WinHttpSendRequest failed (WinHTTP " + std::to_string(GetLastError()) + ")";
        return out;
    }
    if (!WinHttpReceiveResponse(req, nullptr)) {
        WinHttpCloseHandle(req);
        WinHttpCloseHandle(connect);
        out.error = "WinHttpReceiveResponse failed (WinHTTP " + std::to_string(GetLastError()) + ")";
        return out;
    }

    meter.answered();

    DWORD status = 0;
    DWORD status_size = sizeof(status);
    WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                        &status, &status_size, WINHTTP_NO_HEADER_INDEX);
    out.status = static_cast<int>(status);

    { // Retry-After: seconds, or a date
        wchar_t ra[128]{};
        DWORD ra_sz = sizeof(ra);
        if (WinHttpQueryHeaders(req, WINHTTP_QUERY_RETRY_AFTER, WINHTTP_HEADER_NAME_BY_INDEX, ra, &ra_sz, WINHTTP_NO_HEADER_INDEX)) {
            constexpr long long kDay = 24 * 3600;
            long long secs = 0;
            SYSTEMTIME at{};
            FILETIME then{}, now{};
            if (ra[0] >= L'0' && ra[0] <= L'9') secs = _wcstoi64(ra, nullptr, 10);
            else if (WinHttpTimeToSystemTime(ra, &at) && SystemTimeToFileTime(&at, &then)) {
                GetSystemTimeAsFileTime(&now);
                const auto ticks = [](const FILETIME& f) { return static_cast<long long>((static_cast<unsigned long long>(f.dwHighDateTime) << 32) | f.dwLowDateTime); };
                secs = (ticks(then) - ticks(now)) / 10000000;
            }
            out.retry_after = static_cast<int>(secs < 0 ? 0 : secs > kDay ? kDay : secs);
        }
    }

    // Content-Length / Content-Range / encoding / validators. Parsed as
    // text and 64-bit: the DWORD number query silently caps at 4 GB, and a
    // truncated body must be measured against the declared length, never
    // promoted because the socket simply went quiet.
    std::uint64_t body_length = 0; // this response's declared body size, 0 = chunked/unknown
    {
        const auto header = [&](const wchar_t* name) {
            wchar_t buf[512]{};
            DWORD sz = sizeof(buf);
            if (!WinHttpQueryHeaders(req, WINHTTP_QUERY_CUSTOM, name, buf, &sz, WINHTTP_NO_HEADER_INDEX))
                return std::string{};
            return wide_to_utf8(buf);
        };
        out.content_encoding = header(L"Content-Encoding");
        out.etag = header(L"ETag");
        out.last_modified = header(L"Last-Modified");
        const std::string cr = header(L"Content-Range");
        if (!cr.empty()) { // bytes A-B/TOTAL, or bytes */TOTAL on a 416
            const auto slash = cr.rfind('/');
            if (slash != std::string::npos && slash + 1 < cr.size() && cr[slash + 1] != '*')
                out.content_length = std::strtoull(cr.c_str() + slash + 1, nullptr, 10);
            const auto dash = cr.find('-');
            const auto space = cr.find(' ');
            if (dash != std::string::npos && space != std::string::npos && space + 1 < dash &&
                cr[space + 1] != '*') {
                out.range_start = std::strtoull(cr.c_str() + space + 1, nullptr, 10);
                out.has_range = true;
            }
        }
        const std::string cl = header(L"Content-Length");
        if (!cl.empty()) {
            body_length = std::strtoull(cl.c_str(), nullptr, 10);
            if (out.content_length == 0 && out.status != 206) out.content_length = body_length;
            if (out.content_length == 0 && out.status == 206 && out.has_range)
                out.content_length = out.range_start + body_length;
        }
    }

    // A resume the server answered with the whole file (200, Range ignored
    // or If-Range stale) restarts the .part instead of appending a second
    // copy onto the piece already on disk. A 206 starting at the wrong
    // byte is refused before a single byte is written.
    std::uint64_t filed = file_offset;
    if (to_file && file_offset > 0 && out.status == 200 && part_path) {
        to_file->close();
        to_file->open(*part_path, std::ios::binary | std::ios::trunc);
        filed = 0;
        if (!*to_file) out.error = "write failed";
    } else if (to_file && file_offset > 0 && out.status == 206 &&
               (!out.has_range || out.range_start != file_offset)) {
        out.error = "range mismatch: server resumed at byte " + std::to_string(out.range_start) +
                    ", .part holds " + std::to_string(file_offset);
    }

    // Fixed-size reads straight from WinHttpReadData. The old
    // QueryDataAvailable loop treated "nothing available right now"
    // (avail == 0 while a catalogue is still generating/streaming the
    // file) as end-of-file and promoted the truncation.
    constexpr std::size_t kMaxBody = 48u * 1024u * 1024u; // Range probes / runaway servers
    std::vector<char> chunk(256u * 1024u);
    while (out.error.empty()) {
        DWORD want = static_cast<DWORD>(chunk.size());
        if (!to_file) {
            if (out.body.size() >= kMaxBody) break;
            const std::size_t room = kMaxBody - out.body.size();
            if (room < want) want = static_cast<DWORD>(room);
        }
        DWORD got = 0;
        if (!WinHttpReadData(req, chunk.data(), want, &got)) {
            const DWORD code = GetLastError();
            if (to_file)
                out.error = std::string(code == ERROR_WINHTTP_TIMEOUT ? "timeout" : "connection lost") +
                            " (WinHTTP " + std::to_string(code) + ") after " +
                            std::to_string(filed) + " bytes";
            break;
        }
        if (got == 0) break; // real end of body
        if (to_file) {
            to_file->write(chunk.data(), got);
            if (!*to_file) { out.error = "write failed"; break; }
            filed += got;
            out.bytes_received += got;
            meter.bytes += got;
            if (progress && !(*progress)(filed, out.content_length)) {
                out.error = "cancelled";
                break;
            }
        } else {
            out.body.insert(out.body.end(), chunk.begin(), chunk.begin() + got);
            out.bytes_received += got;
            meter.bytes += got;
        }
    }
    if (to_file && out.error.empty() && (out.status == 200 || out.status == 206) && body_length > 0 &&
        out.bytes_received != body_length) { // decompression off for files: received == entity bytes
        // Declared length vs received length: the 2.1-of-11.6 MB case.
        // The .part stays on disk for resume; it is never promoted.
        out.error = "truncated download: received " + std::to_string(out.bytes_received) + " of " +
                    std::to_string(body_length) + " bytes (file holds " + std::to_string(filed) +
                    (out.content_length ? " of " + std::to_string(out.content_length) : "") + ")";
    }

    WinHttpCloseHandle(req);
    WinHttpCloseHandle(connect);
    return out;
}

} // namespace

double net_speed() {
    auto& m = net_meter();
    std::lock_guard lk(m.mu);
    return m.bytes >= 1024.0 * 1024.0 && m.seconds > 0.3 ? m.bytes / m.seconds : 0.0;
}

HttpResponse http_get(const std::wstring& url) { return request(L"GET", url, nullptr, nullptr); }

HttpResponse http_get_file(const std::wstring& url, const std::filesystem::path& file,
                           const std::function<bool(std::uint64_t, std::uint64_t)>& progress) {
    // Resumable download (Ovi, 2026-12-30, Autoguidovie NeTEx CCISS: the
    // browser saved the complete 11.6 MB .xml.gz, Feditor promoted a
    // 2.1 MB truncation into cache and then reused it for a day).
    // Rules now: bytes land in <file>.part with a <file>.part.meta naming
    // the URL and validator (ETag/Last-Modified); a cut connection resumes
    // with Range + If-Range; the .part is renamed onto <file> only when
    // the body is complete against Content-Length/Content-Range. A failed
    // download leaves the .part for the next try, never a half file
    // wearing the final name.
    auto part = file;
    part += L".part";
    auto meta = part;
    meta += L".meta";
    const std::string url_utf8 = wide_to_utf8(url);
    std::string validator, meta_url;
    {
        std::ifstream in(meta);
        for (std::string line; std::getline(in, line);) {
            if (line.rfind("url=", 0) == 0) meta_url = line.substr(4);
            else if (line.rfind("validator=", 0) == 0) validator = line.substr(10);
        }
    }
    std::error_code ec;
    if (std::filesystem::exists(part, ec) && (meta_url != url_utf8 || validator.empty())) {
        // A piece with no proven owner/version is not resumed: splicing two
        // different timetable versions is worse than starting again.
        std::filesystem::remove(part, ec);
        std::filesystem::remove(meta, ec);
        validator.clear();
    }
    HttpResponse r;
    for (int attempt = 0; attempt < 4; ++attempt) {
        const std::uint64_t offset = std::filesystem::exists(part, ec) ? std::filesystem::file_size(part, ec) : 0;
        std::wstring headers;
        if (offset > 0) {
            headers = L"Range: bytes=" + std::to_wstring(offset) + L"-\r\n";
            if (!validator.empty()) headers += L"If-Range: " + utf8_to_wide(validator) + L"\r\n";
        }
        {
            std::ofstream f(part, std::ios::binary | (offset > 0 ? std::ios::app : std::ios::trunc));
            if (!f) { r.error = "write failed"; return r; }
            r = request(L"GET", url, nullptr, headers.empty() ? nullptr : &headers, &f,
                        progress ? &progress : nullptr, &part, offset);
            f.flush();
            if (!f && r.error.empty()) r.error = "write failed";
        }
        r.body.clear();
        if (!r.etag.empty()) validator = r.etag;
        else if (!r.last_modified.empty()) validator = r.last_modified;
        const std::uint64_t held = std::filesystem::exists(part, ec) ? std::filesystem::file_size(part, ec) : 0;
        const bool complete = r.error.empty() && (r.status == 200 || r.status == 206) &&
                              (r.content_length == 0 || held == r.content_length);
        const bool already = r.status == 416 && r.content_length > 0 && held == r.content_length;
        if (complete || already) {
            std::filesystem::remove(file, ec);
            ec.clear();
            std::filesystem::rename(part, file, ec);
            if (ec) { r.error = ec.message(); return r; } // .part kept, not promoted half-way
            std::filesystem::remove(meta, ec);
            r.status = 200;
            r.error.clear();
            return r;
        }
        if (r.error.empty() && r.content_length > 0 && held != r.content_length)
            r.error = "truncated download: file holds " + std::to_string(held) + " of " +
                      std::to_string(r.content_length) + " bytes";
        // Remember whose piece this is before any retry or next launch.
        if (held > 0 && !validator.empty()) {
            std::ofstream m(meta, std::ios::binary | std::ios::trunc);
            m << "url=" << url_utf8 << "\nvalidator=" << validator << "\n";
        }
        const bool retryable = r.error.rfind("cancelled", 0) != 0 && r.error != "write failed" &&
                               (r.status == 0 || r.status == 408 || r.status == 416 || r.status == 429 ||
                                r.status >= 500 || !r.error.empty());
        if (!retryable || attempt == 3) break;
        if (r.status == 416) { // piece longer than the current file: start clean once
            std::filesystem::remove(part, ec);
            std::filesystem::remove(meta, ec);
            validator.clear();
        }
        Sleep(static_cast<DWORD>(1000 << attempt)); // 1s, 2s, 4s: gentle with the catalogue
    }
    return r; // .part + .meta stay for resume; <file> untouched
}

HttpResponse http_get(const std::wstring& url, const std::wstring& extra_headers) {
    return request(L"GET", url, nullptr, &extra_headers);
}

HttpResponse http_post_json(const std::wstring& url, const std::string& json_body) {
    return request(L"POST", url, &json_body, nullptr);
}

HttpResponse http_post(const std::wstring& url, const std::string& body, const std::wstring& extra_headers) {
    return request(L"POST", url, &body, &extra_headers);
}

} // namespace omsi::http
