// uses-cert: stamp-file GOLD 0F2A-6FA7-8B0C-6152
/// @file
/// Numbers used by the pin probe tests. Values only.
#pragma once

#include <cstdint>

#include "core/gpio_number.hpp"
#include "core/quantity.hpp"

namespace platform_test {

/// An allowed GPIO the tests drive.
constexpr core::GpioNumber kTestGpio =
    core::GpioNumber::fixed(3);
/// A second allowed GPIO.
constexpr core::GpioNumber kTestOtherGpio =
    core::GpioNumber::fixed(7);
/// An allowed GPIO of the analog domain: the UART transmit line.
constexpr core::GpioNumber kTestAnalogGpio =
    core::GpioNumber::fixed(11);
/// An allowed GPIO outside the analog domain.
constexpr core::GpioNumber kTestDigitalGpio =
    core::GpioNumber::fixed(37);
/// Time the fixture powers the analog domain, settled by any test start.
constexpr std::uint32_t kRailsBootMs = 0;
/// An allowed GPIO that no fake pin source knows.
constexpr core::GpioNumber kTestUnknownGpio =
    core::GpioNumber::fixed(10);
/// A GPIO outside the allowed list.
constexpr core::GpioNumber kTestForbiddenGpio =
    core::GpioNumber::fixed(4);
/// Shortest accepted duration, in milliseconds.
constexpr std::uint32_t kTestMinMs = 1000;
/// Shortest accepted duration.
constexpr core::Delay<core::s> kTestMin{1};
/// Longest accepted duration.
constexpr core::Delay<core::s> kTestMax{300};
/// Time at which a probe starts.
constexpr std::uint32_t kTestStartMs = 5000;
/// Time just before the clock wraps to zero.
constexpr std::uint32_t kTestNearWrapMs = 0xFFFFFF00;

}  // namespace platform_test
