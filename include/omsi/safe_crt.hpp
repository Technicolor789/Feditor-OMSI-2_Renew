#pragma once
// Portable wrappers for the CRT calls MSVC flags with C4996: the *_s forms on Windows
// (_dupenv_s/fopen_s/strncat_s/sscanf_s), the plain forms elsewhere. No warning is
// suppressed; behaviour matches the calls these replace.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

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

} // namespace omsi::safe_crt
