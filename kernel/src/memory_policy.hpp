#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cerrno>

namespace pn::budget::memory_policy {
using Bytes = std::uint64_t;
constexpr Bytes mib = 1ull << 20;
inline unsigned parse_reserve(const char* text) {
    if (!text || !*text) return 0;
    errno = 0;
    char* end = nullptr;
    auto v = std::strtoul(text, &end, 10);
    if (errno || end == text || *end || (v != 0 && (v < 512 || v > 3072))) return 0;
    return static_cast<unsigned>(v);
}
inline Bytes reserve(Bytes total, unsigned selected_mib) {
    const auto automatic = std::clamp(total / 10, 512 * mib, 1536 * mib);
    if (selected_mib < 512 || selected_mib > 3072) return automatic;
    return std::min(Bytes(selected_mib) * mib, total / 3);
}
inline bool short_of_memory(Bytes total, Bytes available, Bytes swap, Bytes swap_free, unsigned selected_mib) {
    if (!total || !available) return false; // unknown telemetry, as before
    return available < reserve(total, selected_mib) || (swap_free < swap / 5 && available < total / 3);
}
}
