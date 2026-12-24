// uses-cert: stamp-file GOLD 9D50-0D12-2384-065D
/// @file
/// A reading whose detail ends with the bytes that a chip answered.
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

#include "diag/diag_check.hpp"

namespace diag {

/// The words and then the bytes of a detail.
// uses-cert: stamp GOLD A49B-3CF7-C332-3E23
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
