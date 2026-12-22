// uses-cert: stamp-file GOLD C9A9-F58E-2988-DE3D
/// @file
/// How long a tuner route may wait for the radio task.
#pragma once

#include "radio/wait_time.hpp"

namespace radio_api {

/// A tune: a cold DAB tune boots the chip and waits for it, about 8 s.
constexpr radio::WaitMs kTuneReplyBudget{8000};

/// A play, with the load of the list it may need first.
constexpr radio::WaitMs kPlayReplyBudget{6000};

/// A measure of the crystal on two stations, with what plays restored.
constexpr radio::WaitMs kMeasureReplyBudget{30000};

/// An application of crystal values: a reboot and the restore.
constexpr radio::WaitMs kApplyReplyBudget{10000};

}  // namespace radio_api
