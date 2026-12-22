// uses-cert: stamp-file GOLD 42CA-E561-DA34-4CD5
/// @file
/// Puts the DSP back however the test ends.

#include "atest/restore_guard.hpp"

#include <cstddef>

#include "atest/audio_test_constants.hpp"

namespace atest {

namespace {

/// Puts the test signal back, trying again when it does not go.
// uses-cert: stamp GOLD D0AE-0350-490A-6451
bool signalBack(dsp::IDspLineProbe& dsp, dsp::TestSignal signal)
{
    for (std::size_t tried = 0; tried <= kRestoreRetries; ++tried) {
        if (dsp.setTestSignal(signal)) {
            return true;
        }
    }
    return false;
}

/// Puts back the volume and the output mute, once the signal is back.
// uses-cert: stamp GOLD ED92-AB70-956A-71A5
Restore levelsBack(const Bench& bench, const dsp::DspRestorePoint& point)
{
    const bool levelled = bench.volume.setVolume(point.volume).has_value();
    const bool opened = bench.dsp.setOutputMute(point.output).has_value();
    return levelled && opened ? Restore::Done : Restore::Failed;
}

/// Asks once for the program again and waits for it.
// uses-cert: stamp GOLD 0F13-D9EE-38F0-FED7
bool reloaded(const Bench& bench)
{
    if (!bench.dsp.reloadProgram()) {
        return false;
    }
    for (core::Delay<core::ms> waited{0}; waited < kReloadBudget;
         waited = waited + kReloadPoll) {
        if (bench.dsp.programReady()) {
            return true;
        }
        bench.wait.wait(kReloadPoll);
    }
    return false;
}

/// Mutes the speaker; says whether it took.
// uses-cert: stamp GOLD 31DC-9DB3-58EB-C078
bool speakerMuted(dsp::IDspLineProbe& dsp)
{
    return dsp.setOutputMute(dsp::MuteState::Muted).has_value();
}

/// For a signal that does not go back: nothing of it may reach the speaker.
// uses-cert: stamp GOLD C62E-5834-94BE-42F9
Restore recover(const AudioTestPorts& ports,
    const dsp::DspRestorePoint& point)
{
    const Bench& bench = ports.bench;
    const bool held = speakerMuted(bench.dsp);
    if (!ports.conditions.analog.analogOn()) {
        return Restore::Failed;
    }
    if (reloaded(bench) && signalBack(bench.dsp, point.signal)) {
        return levelsBack(bench, point);
    }
    // A reload that did happen opened the speaker again.
    const bool muted = speakerMuted(bench.dsp) || held;
    return muted ? Restore::MutedWithFault : Restore::Failed;
}

}  // namespace

// uses-cert: stamp GOLD D331-7DEE-D7FE-CFA2
RestoreGuard::~RestoreGuard()
{
    outcome_ = signalBack(ports_.bench.dsp, point_.signal)
        ? levelsBack(ports_.bench, point_)
        : recover(ports_, point_);
}

}  // namespace atest
