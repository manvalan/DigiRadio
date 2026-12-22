// uses-cert: stamp-file GOLD AC25-6FC5-9170-A388
/// @file
/// Sizes of the audio command mailbox. Values only: no function lives here.
#pragma once

#include <cstddef>

namespace dsp {

/// Commands the mailbox holds: waiting, being carried out or answered and
/// not yet collected.
constexpr std::size_t kAudioMailboxCapacity = 8;

/// Commands the DSP task carries out in one tick, so that the service keeps
/// its period.
constexpr std::size_t kCommandsPerTick = 1;

}  // namespace dsp
