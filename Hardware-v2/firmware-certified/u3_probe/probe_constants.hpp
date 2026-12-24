// uses-cert: stamp-file GOLD 3F25-F3B8-FF46-24EC
/// @file
/// Names and sizes of the U3 probe report. This file holds values only.
#pragma once

#include <cstddef>
#include <string_view>

namespace u3probe {

/// Name of the health member.
inline constexpr std::string_view kSectionName = "u3_probe";

/// Probes of one run: the bit-bang one and the five through SPI.
inline constexpr std::size_t kProbeCount = 6;

/// Label of the reference probe, read by hand.
inline constexpr char kBitBangLabel = 'a';

/// The member while the probes have not all ended.
inline constexpr std::string_view kPendingJson = R"({"state":"pending"})";

/// The digits of a hexadecimal text.
inline constexpr std::string_view kHexDigits = "0123456789ABCDEF";

/// Bits of the low digit of a byte.
inline constexpr unsigned kNibbleBits = 4;

/// Mask of one digit.
inline constexpr unsigned kNibbleMask = 0xF;

}  // namespace u3probe
