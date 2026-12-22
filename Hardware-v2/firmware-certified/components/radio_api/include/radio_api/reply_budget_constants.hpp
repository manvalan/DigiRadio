// uses-cert: stamp-file GOLD FF40-018C-6D73-A856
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

}  // namespace radio_api
