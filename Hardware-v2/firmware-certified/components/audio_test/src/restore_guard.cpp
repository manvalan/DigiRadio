// uses-cert: stamp-file GOLD 49A4-6891-337C-74D8
/// @file
/// Puts the DSP back however the test ends.

#include "atest/restore_guard.hpp"

namespace atest {

// uses-cert: stamp GOLD FA8D-2D55-5FFD-7471
RestoreGuard::~RestoreGuard()
{
    const bool silenced =
        bench_.dsp.setTestSignal(point_.signal).has_value();
    const bool levelled =
        silenced && bench_.volume.setVolume(point_.volume).has_value();
    const bool opened =
        bench_.dsp.setOutputMute(point_.output).has_value();
    outcome_ = levelled && opened ? Restore::Done : Restore::Failed;
}

}  // namespace atest
