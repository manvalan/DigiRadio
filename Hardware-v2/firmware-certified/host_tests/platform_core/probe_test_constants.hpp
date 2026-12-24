// uses-cert: stamp-file GOLD 5F1D-ACD3-C4F2-6CD8
/// @file
/// Numbers used by the pin probe tests. Values only.
#pragma once

#include <cstdint>

#include "core/gpio_number.hpp"
#include "core/point.hpp"
#include "core/quantity.hpp"
#include "../instant_at.hpp"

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
constexpr auto kRailsBoot = test_time::at(core::Delay<core::ms>{0});
/// An allowed GPIO that no fake pin source knows.
constexpr core::GpioNumber kTestUnknownGpio =
    core::GpioNumber::fixed(10);
/// A GPIO outside the allowed list.
constexpr core::GpioNumber kTestForbiddenGpio =
    core::GpioNumber::fixed(4);
/// Shortest accepted duration, in milliseconds.
constexpr core::Delay<core::ms> kTestMinTime{1000};
/// Shortest accepted duration.
constexpr core::Delay<core::s> kTestMin{1};
/// Longest accepted duration.
constexpr core::Delay<core::s> kTestMax{300};
/// Time at which a probe starts.
constexpr auto kTestStart = test_time::at(core::Delay<core::ms>{5000});
/// A start far beyond the turn of a 32-bit count of milliseconds.
constexpr auto kTestLateStart =
    test_time::at(core::Delay<core::ms>{std::int64_t{0x1FFFFFF00}});

}  // namespace platform_test
