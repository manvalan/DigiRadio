// uses-cert: stamp-file GOLD DE7A-4113-61F0-8B0A
/// @file
/// A reading whose detail ends with the bytes that a chip answered.
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

#include "diag/diag_check.hpp"

namespace diag {

/// The words and then the bytes of a detail.
// uses-cert: stamp GOLD BF56-F7BF-758B-4E4B
struct HexDetail {
    /// Words before the digits, the separator included.
    std::string_view words;
    /// Bytes written as two upper case digits each.
    std::span<const std::uint8_t> bytes;
};

/// A reading taken at the given uptime; a detail that does not fit is cut.
[[nodiscard]] Reading makeHexReading(Outcome outcome, const HexDetail& detail,
                                     std::uint32_t takenAtMs) noexcept;

}  // namespace diag
