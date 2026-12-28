#pragma once
// Portable wrappers for the CRT calls MSVC flags with C4996: the *_s forms on Windows
// (_dupenv_s/fopen_s/strncat_s/sscanf_s), the plain forms elsewhere. No warning is
// suppressed; behaviour matches the calls these replace.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>

namespace omsi::safe_crt {

// Value of an environment variable, or "" when unset (callers that must tell
// "unset" from "set but empty" use env_set below, as getenv(...) != nullptr did).
inline std::string env(const char* name) {
#ifdef _WIN32
    char* buf = nullptr;
    std::size_t len = 0;
    if (_dupenv_s(&buf, &len, name) == 0 && buf) {
        std::string value(buf);
        std::free(buf);
        return value;
    }
    return {};
#else
    const char* e = std::getenv(name);
    return e ? std::string(e) : std::string{};
#endif
}

inline bool env_set(const char* name) {
#ifdef _WIN32
    char* buf = nullptr;
    std::size_t len = 0;
    if (_dupenv_s(&buf, &len, name) == 0 && buf) {
        std::free(buf);
        return true;
    }
    return false;
#else
    return std::getenv(name) != nullptr;
#endif
}

inline std::FILE* fopen(const char* path, const char* mode) noexcept {
#ifdef _WIN32
    std::FILE* f = nullptr;
    return ::fopen_s(&f, path, mode) == 0 ? f : nullptr;
#else
    return std::fopen(path, mode);
#endif
}

// _wfopen with the same contract, backed by _wfopen_s on Windows (wide paths keep
// working for names outside the ANSI code page, as _wfopen allowed).
inline std::FILE* wfopen(const wchar_t* path, const wchar_t* mode) noexcept {
#ifdef _WIN32
    std::FILE* f = nullptr;
    return ::_wfopen_s(&f, path, mode) == 0 ? f : nullptr;
#else
    char narrow_path[4096]{}, narrow_mode[16]{};
    if (std::wcstombs(narrow_path, path, sizeof(narrow_path) - 1) == static_cast<std::size_t>(-1) ||
        std::wcstombs(narrow_mode, mode, sizeof(narrow_mode) - 1) == static_cast<std::size_t>(-1))
        return nullptr;
    return std::fopen(narrow_path, narrow_mode);
#endif
}

// Append src to the NUL-terminated dst (dst_size includes the terminator), truncating
// exactly as strncat(dst, src, dst_size - strlen(dst) - 1) did.
inline void append_cstr(char* dst, std::size_t dst_size, const char* src) noexcept {
#ifdef _WIN32
    ::strncat_s(dst, dst_size, src, _TRUNCATE);
#else
    const std::size_t used = std::strlen(dst);
    if (used + 1 < dst_size) std::strncat(dst, src, dst_size - used - 1);
#endif
}

// "lat , lon" with an optional trailing character: the sscanf(" %lf , %lf %c") the
// own-line window used, returning the conversion count the same way.
inline int scan_lat_lon(const char* text, double& lat, double& lon, char& rest) noexcept {
#ifdef _WIN32
    return ::sscanf_s(text, " %lf , %lf %c", &lat, &lon, &rest, 1u);
#else
    return std::sscanf(text, " %lf , %lf %c", &lat, &lon, &rest);
#endif
}

// getenv with the exact old contract (nullptr when unset, "" when set empty, pointer
// stays valid), backed by _dupenv_s on Windows. Values are cached for the process,
// as the environment switches read through this are startup/test switches.
inline const char* env_cached(const char* name) {
    static std::mutex mu;
    static std::unordered_map<std::string, std::unique_ptr<std::string>> cache;
    std::lock_guard<std::mutex> lock(mu);
    const auto it = cache.find(name);
    if (it != cache.end()) return it->second ? it->second->c_str() : nullptr;
    std::unique_ptr<std::string> value;
#ifdef _WIN32
    char* buf = nullptr;
    std::size_t len = 0;
    if (_dupenv_s(&buf, &len, name) == 0 && buf) {
        value = std::make_unique<std::string>(buf);
        std::free(buf);
    }
#else
    if (const char* e = std::getenv(name)) value = std::make_unique<std::string>(e);
#endif
    const char* out = value ? value->c_str() : nullptr;
    cache.emplace(name, std::move(value));
    return out;
}

// _wgetenv with the same contract, backed by _wdupenv_s (Windows only, as _wgetenv was).
inline const wchar_t* env_cached_wide(const wchar_t* name) {
#ifdef _WIN32
    static std::mutex mu;
    static std::unordered_map<std::wstring, std::unique_ptr<std::wstring>> cache;
    std::lock_guard<std::mutex> lock(mu);
    const auto it = cache.find(name);
    if (it != cache.end()) return it->second ? it->second->c_str() : nullptr;
    std::unique_ptr<std::wstring> value;
    wchar_t* buf = nullptr;
    std::size_t len = 0;
    if (_wdupenv_s(&buf, &len, name) == 0 && buf) {
        value = std::make_unique<std::wstring>(buf);
        std::free(buf);
    }
    const wchar_t* out = value ? value->c_str() : nullptr;
    cache.emplace(name, std::move(value));
    return out;
#else
    (void)name;
    return nullptr;
#endif
}

// sscanf for numeric formats (no %s/%c buffers, which sscanf_s would need sizes for),
// returning the conversion count exactly as sscanf did.
template <typename... Args>
inline int scan(const char* text, const char* fmt, Args... args) noexcept {
#ifdef _WIN32
    return ::sscanf_s(text, fmt, args...);
#else
    return std::sscanf(text, fmt, args...);
#endif
}

// std::filesystem::u8path (deprecated in C++20): a path from UTF-8 text.
inline std::filesystem::path u8_path(std::string_view utf8) {
    return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
}

} // namespace omsi::safe_crt
