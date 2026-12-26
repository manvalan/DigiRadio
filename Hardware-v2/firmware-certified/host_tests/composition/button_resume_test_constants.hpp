// uses-cert: stamp-file GOLD A7F8-B14C-43A2-935A
/// @file
/// Values of the tests of the resume after the touch of the button.
#pragma once

#include "core/point.hpp"
#include "svc/station_constants.hpp"

namespace button_resume_test {

/// Rounds of the services loop that outlast the climb of the volume.
inline constexpr int kRampRounds = 30;

/// The station kept: not the one a radio never tuned starts on.
inline constexpr core::Frequency<core::kHz> kStationKhz{svc::kFmMax};

}  // namespace button_resume_test
