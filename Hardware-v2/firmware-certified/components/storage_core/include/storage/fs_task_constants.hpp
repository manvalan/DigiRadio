// uses-cert: stamp-file GOLD CCC0-073B-33C3-9154
/// @file
/// Waits of the fs task. Values only: no function lives here.
#pragma once

#include "core/quantity.hpp"

namespace storage {

/// Longest the fs task waits on its queue before it beats again.
inline constexpr core::Delay<core::ms> kFsQueueWait{500};

/// Pause of the fs task between two rounds: one tick at HZ 100.
inline constexpr core::Delay<core::ms> kFsRoundPause{10};

}  // namespace storage
