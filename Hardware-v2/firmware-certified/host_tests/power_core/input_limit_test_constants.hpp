// uses-cert: stamp-file GOLD 30A4-BB12-0987-E41E
/// @file
/// Values of the tests of the input current limit and of the bus of a round.
#pragma once

#include <array>
#include <cstdint>

namespace power_test {

/// One byte of REG13 and the limit it stands for, in milliamperes.
// uses-cert: stamp GOLD D8BA-F9E4-E666-51FD
struct LimitCase {
    /// REG13 as read.
    std::uint8_t byte;
    /// IDPM_LIM as a current.
    std::int32_t milliamperes;
};

/// The ends and the middle of IDPM_LIM, and one with both DPM flags set.
constexpr std::array kLimitCases{
    LimitCase{0x00, 100}, LimitCase{0x1B, 1450}, LimitCase{0x3F, 3250},
    LimitCase{0xDB, 1450}};

/// REG13 of the middle case.
constexpr std::uint8_t kMiddleDpmByte = 0x1B;

/// Its limit in milliamperes.
constexpr std::int32_t kMiddleLimitMa = 1450;

/// The charger registers one round reads once its conversion has ended, in
/// order, as the firmware read them before IDPM_LIM was kept.
constexpr std::array<std::uint8_t, 22> kRoundChargerReads{
    0x0B, 0x0C, 0x0C, 0x04, 0x07, 0x06, 0x03, 0x05, 0x07, 0x08, 0x06,
    0x03, 0x11, 0x02, 0x0E, 0x0F, 0x11, 0x12, 0x02, 0x02, 0x0E, 0x13};

/// The only charger register one round writes: the start of a conversion.
constexpr std::array<std::uint8_t, 1> kRoundChargerWrites{0x02};

/// Calls one round makes to the gauge.
constexpr std::size_t kRoundGaugeCalls = 7;

}  // namespace power_test
