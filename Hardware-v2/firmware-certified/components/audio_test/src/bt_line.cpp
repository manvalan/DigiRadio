// uses-cert: stamp-file GOLD 3D2E-1953-F1C7-4D86
/// @file
/// L2: from the DSP to the Bluetooth speaker.

#include "atest/lines.hpp"
#include "atest/verdict.hpp"

namespace atest {

namespace {

/// Why the module's side failed, in the words of the report.
// uses-cert: stamp GOLD 1D7E-43F3-31CE-3A17
FailReason reasonOf(bt1058::A2dpFailure why)
{
    return why == bt1058::A2dpFailure::NotStreaming
        ? FailReason::NotStreaming
        : FailReason::SourceError;
}

/// Why the module's side was not tried, in the words of the report.
// uses-cert: stamp GOLD 7ACD-81B0-FCCA-877A
NotRunReason reasonOf(bt1058::A2dpSkip why)
{
    if (why == bt1058::A2dpSkip::AnalogOff) {
        return NotRunReason::AnalogOff;
    }
    return why == bt1058::A2dpSkip::NoSpeaker
        ? NotRunReason::NoSpeaker
        : NotRunReason::ModuleNotReady;
}

/// The result of a line whose levels are good, given the module's answer.
// uses-cert: stamp GOLD A5D3-4DFA-EE4E-C5C8
struct ModuleVerdict {
    /// The result by the levels.
    const LineResult& levels;

    // uses-cert: stamp GOLD 9B84-1E39-95D0-97D4
    LineResult operator()(const bt1058::A2dpPass& /*pass*/) const
    {
        return levels;
    }

    // uses-cert: stamp GOLD FACD-2347-E9AC-D800
    LineResult operator()(const bt1058::A2dpFail& fail) const
    {
        return LineFail{
            reasonOf(fail.why), std::get<LinePass>(levels).seen};
    }

    // uses-cert: stamp GOLD 6E95-7A85-A2BE-F96B
    LineResult operator()(const bt1058::A2dpNotRun& skipped) const
    {
        return LineNotRun{reasonOf(skipped.why)};
    }
};

/// A reading taken from now on, or nothing within the budget.
// uses-cert: stamp GOLD C797-74C8-AAA3-FA0D
std::optional<bt1058::A2dpOutcome> awaitModule(const AudioTestPorts& ports)
{
    const core::Instant<core::ms> since = ports.bench.clock.now();
    ports.sources.a2dp.refresh();
    auto outcome = ports.sources.a2dp.check(since);
    while (!outcome
        && ports.bench.clock.now() - since < kA2dpProbeBudget) {
        ports.bench.wait.wait(kA2dpPoll);
        outcome = ports.sources.a2dp.check(since);
    }
    return outcome;
}

/// The volume goes down before the tone starts and the speaker opens.
// uses-cert: stamp GOLD EF23-3440-F560-06BF
Step soundTheTone(const AudioTestPorts& ports)
{
    if (!ports.bench.volume.setVolume(kTestVolume)) {
        return std::unexpected(LineFail{FailReason::DspError});
    }
    return dspStep(ports.bench.dsp.setTestSignal(dsp::TestSignal::Tone))
        .and_then([&ports] {
            return dspStep(
                ports.bench.dsp.setOutputMute(dsp::MuteState::Passing));
        });
}

/// The speaker meter again, with the output muted.
// uses-cert: stamp GOLD 4D23-F653-0E52-0FDE
Contrasted againstMute(const AudioTestPorts& ports, dsp::StereoLevel on)
{
    return dspStep(ports.bench.dsp.setOutputMute(dsp::MuteState::Muted))
        .and_then([&ports] {
            return measureAfter(
                ports.bench, kSpeakerMeter, kSettleAfterDsp);
        })
        .transform([on](dsp::StereoLevel muted) {
            return Contrast{on, muted};
        });
}

/// The levels of the line, and the module's answer asked while the tone is
/// on.
// uses-cert: stamp GOLD 8E83-EEDE-4B7E-85F6
Contrasted measureSpeaker(const AudioTestPorts& ports,
    std::optional<bt1058::A2dpOutcome>& module)
{
    return soundTheTone(ports)
        .and_then([&ports] {
            return measureAfter(
                ports.bench, kSpeakerMeter, kSettleAfterDsp);
        })
        .and_then([&ports, &module](dsp::StereoLevel on) {
            module = awaitModule(ports);
            return againstMute(ports, on);
        });
}

}  // namespace

// uses-cert: stamp GOLD 8525-3FB8-6ADA-63D8
LineResult runDspToBtLine(const AudioTestPorts& ports)
{
    std::optional<bt1058::A2dpOutcome> module;
    const LineResult levels =
        judge(measureSpeaker(ports, module), kOnSpeaker);
    if (!std::holds_alternative<LinePass>(levels)) {
        return levels;
    }
    if (!module) {
        return LineNotRun{NotRunReason::NoFreshReading};
    }
    return std::visit(ModuleVerdict{levels}, *module);
}

}  // namespace atest
