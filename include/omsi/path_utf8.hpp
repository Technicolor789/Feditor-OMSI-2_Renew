#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace omsi {

// UTF-8 text of a path. std::filesystem::path::string() converts through the ANSI code page
// on Windows and throws for characters it cannot map (OMSI content has Cyrillic, umlaut and
// CJK file names), so loaders use this for logs, cache keys and extension checks.
[[nodiscard]] inline std::string path_utf8(const std::filesystem::path& p) {
    const auto s = p.u8string();
    return std::string(s.begin(), s.end());
}

// Path from UTF-8 text (the reverse of path_utf8). std::filesystem::u8path is deprecated in
// C++20; constructing from a std::u8string keeps the same UTF-8 reading on Windows.
[[nodiscard]] inline std::filesystem::path path_from_utf8(std::string_view s) {
    return std::filesystem::path(std::u8string(s.begin(), s.end()));
}

} // namespace omsi
