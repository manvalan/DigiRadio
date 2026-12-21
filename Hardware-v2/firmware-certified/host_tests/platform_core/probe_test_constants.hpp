// uses-cert: stamp-file GOLD 1C1A-C94E-FF8B-30AF
/// @file
/// Numbers used by the pin probe tests. Values only.
#pragma once

#include <cstdint>

namespace platform_test {

/// An allowed GPIO the tests drive.
constexpr std::uint8_t kTestGpio = 3;
/// A second allowed GPIO.
constexpr std::uint8_t kTestOtherGpio = 7;
/// An allowed GPIO of the analog domain: the UART transmit line.
constexpr std::uint8_t kTestAnalogGpio = 11;
/// An allowed GPIO outside the analog domain.
constexpr std::uint8_t kTestDigitalGpio = 37;
/// Time the fixture powers the analog domain, settled by any test start.
constexpr std::uint32_t kRailsBootMs = 0;
/// An allowed GPIO that no fake pin source knows.
constexpr std::uint8_t kTestUnknownGpio = 10;
/// A GPIO outside the allowed list.
constexpr std::uint32_t kTestForbiddenGpio = 4;
/// Shortest accepted duration, in milliseconds.
constexpr std::uint32_t kTestMinMs = 1000;
/// Longest accepted duration, in milliseconds.
constexpr std::uint32_t kTestMaxMs = 300000;
/// Time at which a probe starts.
constexpr std::uint32_t kTestStartMs = 5000;
/// Time just before the clock wraps to zero.
constexpr std::uint32_t kTestNearWrapMs = 0xFFFFFF00;

}  // namespace platform_test
