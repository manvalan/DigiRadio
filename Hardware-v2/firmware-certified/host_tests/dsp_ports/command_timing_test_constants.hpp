// uses-cert: stamp-file GOLD 150E-092A-0007-3FD5
/// @file
/// Times of the tests of the duration of the mixer commands. Values only:
/// no function lives here.
#pragma once

#include <array>
#include <chrono>

namespace dsp_ports::test {

/// What switching the power of the optical output adds to a change of
/// scene, which the bench does not write: the slew of its mute and the
/// transfers of the register.
constexpr std::chrono::milliseconds kPowerSwitchAllowance{25};

/// A timeout of a mixer command is not larger than the need by more than
/// this.
constexpr std::chrono::milliseconds kCommandSlack{100};

/// Five bands away from flat, as a profile of the app sends them.
constexpr std::array<double, 5> kProfileCentresHz{103, 369, 1128, 3169,
                                                  7414};
constexpr std::array<double, 5> kProfileGainsDb{5, 2, 0.5, -1, -2};
constexpr double kProfileQ = 1;

}  // namespace dsp_ports::test
