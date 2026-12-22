// uses-cert: stamp-file GOLD 2772-4D0F-EA3C-662A
/// @file
/// How long a tuner route may wait for the radio task.
#pragma once

#include "radio/wait_time.hpp"

namespace radio_api {

/// A tune: a cold DAB tune boots the chip and waits for it, about 8 s.
constexpr radio::WaitMs kTuneReplyBudget{8000};

/// A play, with the load of the list it may need first.
constexpr radio::WaitMs kPlayReplyBudget{6000};

}  // namespace radio_api
