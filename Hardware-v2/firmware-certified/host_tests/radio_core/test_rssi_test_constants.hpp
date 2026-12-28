// uses-cert: stamp-file GOLD BA3A-D1D4-A4EF-EE98
/// @file
/// TEST_GET_RSSI as AN649 gives it (pp. 63 and 212), written by hand and
/// not taken from the code under test.
#pragma once

#include <array>
#include <cstdint>

namespace radio_test {

/// The command: opcode 0xE5 and a zero ARG1.
constexpr std::uint8_t kTestRssiOp = 0xE5;
constexpr std::array<std::uint8_t, 2> kTestRssiBytes{0xE5, 0x00};

/// A whole read of -1.5 dBuV: lead-in, STATUS0 with CTS, three status
/// bytes, RESP4-5 = 0xFE80 low byte first.
constexpr std::array<std::uint8_t, 7> kNegativeRssiRead{
    0x00, 0x80, 0x00, 0x00, 0x00, 0x80, 0xFE};
constexpr std::int16_t kNegativeRssiQ8 = -384;

/// A whole read of +43.25 dBuV: RESP4-5 = 0x2B40.
constexpr std::array<std::uint8_t, 7> kStrongRssiRead{
    0x00, 0x80, 0x00, 0x00, 0x00, 0x40, 0x2B};
constexpr std::int16_t kStrongRssiQ8 = 11072;

/// A read that stops after the status: no RESP4-5.
constexpr std::array<std::uint8_t, 5> kStatusOnlyRead{
    0x00, 0x80, 0x00, 0x00, 0x00};

}  // namespace radio_test
