#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace omsi::http {

struct HttpResponse {
    int status = 0;
    std::vector<std::uint8_t> body;
    std::string error;
    // From Content-Length or Content-Range total (bytes A-B/TOTAL). 0 if unknown.
    std::uint64_t content_length = 0;
    // Body bytes actually received in this response (for a resumed file
    // download: only the new piece, not the piece already on disk).
    std::uint64_t bytes_received = 0;
    // Content-Range start (bytes A-B/TOTAL), when the server sent one.
    std::uint64_t range_start = 0;
    bool has_range = false;
    // Response headers a resumable download needs to prove the .part on disk
    // still belongs to the same file version (CCISS NeTEx, Ovi 2026-12-30:
    // browser 11.6 MB complete, Feditor promoted a 2.1 MB truncation).
    std::string content_encoding;
    std::string etag;
    std::string last_modified;
    // Seconds the server asks to be left alone (Retry-After, a number or a date). 0 if it does not say.
    int retry_after = 0;
};

// Bytes a second of what came down lately, all the downloads at once (0: too little to tell).
[[nodiscard]] double net_speed();

[[nodiscard]] HttpResponse http_get(const std::wstring& url);
// Optional extra request headers (e.g. L"Range: bytes=0-1023\r\n").
[[nodiscard]] HttpResponse http_get(const std::wstring& url, const std::wstring& extra_headers);
// Straight to a file (any size). progress(received, total or 0) returns false to stop.
[[nodiscard]] HttpResponse http_get_file(const std::wstring& url, const std::filesystem::path& file,
                                         const std::function<bool(std::uint64_t, std::uint64_t)>& progress = {});
[[nodiscard]] HttpResponse http_post_json(const std::wstring& url, const std::string& json_body);
// POST with headers of the caller's own (a "Content-Type: ...\r\n" there replaces application/json).
[[nodiscard]] HttpResponse http_post(const std::wstring& url, const std::string& body, const std::wstring& extra_headers);

} // namespace omsi::http
