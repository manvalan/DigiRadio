// uses-cert: stamp-file GOLD 863E-11B1-29B9-F2B9
/// @file
/// Waits of the fs task. Values only: no function lives here.
#pragma once

#include "core/quantity.hpp"

namespace storage {

/// Longest the fs task waits on its queue before it beats again.
inline constexpr core::Delay<core::ms> kFsQueueWait{100};

/// Pause of the fs task between two rounds: one tick at HZ 100.
inline constexpr core::Delay<core::ms> kFsRoundPause{10};

}  // namespace storage
