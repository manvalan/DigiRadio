// uses-cert: stamp-file GOLD 7BF8-EF23-756D-E4F7
/// @file
/// Times of the tests of the duration of the mixer commands. Values only:
/// no function lives here.
#pragma once

#include <chrono>

namespace dsp_ports::test {

/// What switching the power of the optical output adds to a change of
/// scene, which the bench does not write: the slew of its mute and the
/// transfers of the register.
constexpr std::chrono::milliseconds kPowerSwitchAllowance{25};

/// A timeout of a mixer command is not larger than the need by more than
/// this.
constexpr std::chrono::milliseconds kCommandSlack{100};

}  // namespace dsp_ports::test
