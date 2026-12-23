// uses-cert: stamp-file GOLD B0B0-67EA-4C34-CA7D
/// @file
/// How long a tuner route may wait for the radio task.
#pragma once

#include "api/api_constants.hpp"
#include "core/quantity.hpp"

namespace radio_api {

/// A tune: a cold DAB tune boots the chip and waits for it, about 8 s.
constexpr core::Delay<core::ms> kTuneReplyBudget{8000};

/// A play, with the load of the list it may need first.
constexpr core::Delay<core::ms> kPlayReplyBudget{6000};

/// A caller that must not be held: the reply time every port promises. A
/// command already running then ends by itself and shows in what the radio
/// publishes.
constexpr core::Delay<core::ms> kBackgroundReplyBudget{
    api::kPortReplyTimeoutMs};

/// How long the adapter may wait for each call of the tuner port.
// uses-cert: stamp GOLD 4EA0-E260-E274-727D
struct ReplyBudgets {
    /// A tune.
    core::Delay<core::ms> tune;
    /// A play, with the load of the list.
    core::Delay<core::ms> play;
};

/// The budgets of the HTTP routes: a listener waits for the outcome.
constexpr ReplyBudgets kRouteReplyBudgets{kTuneReplyBudget,
                                          kPlayReplyBudget};

/// The budgets of a task with other work to do.
constexpr ReplyBudgets kBackgroundReplyBudgets{kBackgroundReplyBudget,
                                               kBackgroundReplyBudget};

/// A measure of the crystal on two stations, with what plays restored.
constexpr core::Delay<core::ms> kMeasureReplyBudget{30000};

/// An application of crystal values: a reboot and the restore.
constexpr core::Delay<core::ms> kApplyReplyBudget{10000};

/// Time between the budget of a scan job and the deadline of its caller:
/// room to give the station back and to answer.
constexpr core::Delay<core::ms> kScanReplyMargin{1000};

}  // namespace radio_api
