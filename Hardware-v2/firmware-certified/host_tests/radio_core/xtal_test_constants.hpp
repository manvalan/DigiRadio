// uses-cert: stamp-file GOLD 0B43-11EC-4620-FE0E
/// @file
/// Values of the crystal calibration tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// The calibrated values of the record tests.
constexpr std::uint8_t kRecordBias = 80;
constexpr std::uint8_t kRecordTrim = 3;
constexpr std::int32_t kRecordHertz = 19199750;

/// The NVS record of the values above: version, bias, trim, frequency low
/// byte first, CRC-32 (IEEE) of the seven bytes low byte first.
constexpr std::array<std::uint8_t, 11> kRecordImage = {
    1, 80, 3, 0x06, 0xF7, 0x24, 0x01, 0x54, 0x4D, 0x3A, 0x63};

/// The legacy U1 record of the same values: bias, trim, frequency high byte
/// first.
constexpr std::array<std::uint8_t, 6> kLegacyImage = {80,   3,    0x01,
                                                     0x24, 0xF7, 0x06};

/// An erased EEPROM.
constexpr std::array<std::uint8_t, 6> kErasedLegacy = {0xFF, 0xFF, 0xFF,
                                                       0xFF, 0xFF, 0xFF};

/// Positions of the NVS record that a test spoils.
constexpr std::size_t kSpoiledVersionAt = 0;
constexpr std::size_t kSpoiledCrcAt = 7;

/// A version that does not exist.
constexpr std::uint8_t kFutureVersion = 2;

/// One past the largest trim and bias.
constexpr std::uint8_t kBiasPastRange = 128;
constexpr std::uint8_t kTrimPastRange = 64;

/// Turns of the concurrent test.
constexpr int kChurnTurns = 2000;

}  // namespace radio_test
