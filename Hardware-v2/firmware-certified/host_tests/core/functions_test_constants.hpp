// uses-cert: stamp-file GOLD 3B7E-99A4-1CE5-023F
/// @file
/// Values used only by the tests of the core functions and flash regions.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace core_test {

/// The standard check input of CRC-32 and its published result.
constexpr std::string_view kCrc32CheckInput = "123456789";
constexpr std::uint32_t kCrc32CheckValue = 0xCBF43926;

/// A threshold in dBm, a hysteresis in dB and their sum.
constexpr std::int32_t kThreshold = -70;
constexpr std::int32_t kHysteresis = 8;
constexpr std::int32_t kRaisedThreshold = -62;
constexpr std::int32_t kLoweredThreshold = -78;

/// A text and its length in bytes.
constexpr std::string_view kSampleText = "radio";
constexpr std::int64_t kSampleTextBytes = 5;

/// A factory identifier, and the two blank reads.
constexpr std::array<std::uint8_t, 8> kSampleEui{0, 4, 163, 0, 0, 0, 0, 255};
constexpr std::array<std::uint8_t, 8> kZeroEui{};
constexpr std::array<std::uint8_t, 8> kErasedEui{255, 255, 255, 255,
                                                 255, 255, 255, 255};

/// A region, in bytes, and a length that is negative.
constexpr std::int64_t kRegionStart = 0x10000;
constexpr std::int64_t kRegionLength = 0x1000;
constexpr std::int64_t kNegativeLength = -1;

}  // namespace core_test
