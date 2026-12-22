// uses-cert: stamp-file GOLD 80E1-C9E9-84ED-A3AB
/// @file
/// How long a tuner route may wait for the radio task.
#pragma once

#include "core/quantity.hpp"

namespace radio_api {

/// A tune: a cold DAB tune boots the chip and waits for it, about 8 s.
constexpr core::Delay<core::ms> kTuneReplyBudget{8000};

/// A play, with the load of the list it may need first.
constexpr core::Delay<core::ms> kPlayReplyBudget{6000};

/// A measure of the crystal on two stations, with what plays restored.
constexpr core::Delay<core::ms> kMeasureReplyBudget{30000};

/// An application of crystal values: a reboot and the restore.
constexpr core::Delay<core::ms> kApplyReplyBudget{10000};

/// Time between the budget of a scan job and the deadline of its caller:
/// room to give the station back and to answer.
constexpr core::Delay<core::ms> kScanReplyMargin{1000};

}  // namespace radio_api
