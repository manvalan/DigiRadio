// uses-cert: stamp-file GOLD 3AE7-400A-FDF3-53AD
/// @file
/// The whole audio test.

#include "atest/runner.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include "atest/audio_test_constants.hpp"
#include "atest/lines.hpp"
#include "atest/restore_guard.hpp"

namespace atest {

namespace {

/// The test of each line, in the order of AudioLine.
constexpr std::array<LineResult (*)(const AudioTestPorts&), kAudioLineCount>
    kLineTests{runRadioLine, runDspToBtLine, runDspToEsp32Line,
        runEsp32ToDspLine, runToslinkLine};

/// The line was left out because the whole test was cut short.
// uses-cert: stamp GOLD 1F91-C467-3224-3244
bool cutShort(const LineResult& line)
{
    const auto* skipped = std::get_if<LineNotRun>(&line);
    return skipped != nullptr
        && (skipped->why == NotRunReason::PowerLost
            || skipped->why == NotRunReason::Deadline);
}

/// The verdict on the lines and the restore.
// uses-cert: stamp GOLD 1D93-AB0C-77CF-5560
Overall overallOf(const AudioTestReport& report)
{
    if (std::ranges::any_of(report.lines, cutShort)) {
        return Overall::Aborted;
    }
    const bool failed = report.restore == Restore::Failed
        || std::ranges::any_of(report.lines, [](const LineResult& line) {
               return std::holds_alternative<LineFail>(line);
           });
    if (failed) {
        return Overall::Fail;
    }
    const bool skipped =
        std::ranges::any_of(report.lines, [](const LineResult& line) {
            return std::holds_alternative<LineNotRun>(line);
        });
    return skipped ? Overall::PassWithNotRun : Overall::Pass;
}

}  // namespace

// uses-cert: stamp GOLD 44A0-1BFC-3B52-343A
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

// uses-cert: stamp GOLD 19E6-1732-DA22-0172
std::optional<Refusal> AudioTestRunner::refusal() const
{
    const Conditions& now = ports_.conditions;
    if (!now.analog.analogOn()) {
        return Refusal::AnalogOff;
    }
    if (now.update.inProgress()) {
        return Refusal::Updating;
    }
    if (now.restart.restartScheduled()) {
        return Refusal::RestartScheduled;
    }
    if (now.fade.fading()) {
        return Refusal::Fading;
    }
    return chipRefusal();
}

/// What the DSP and the bridge to it say.
// uses-cert: stamp GOLD 15A9-7BF0-8BD7-E9EA
std::optional<Refusal> AudioTestRunner::chipRefusal() const
{
    if (ports_.conditions.bridge.state() != dsp::BridgeState::Closed) {
        return Refusal::BridgeOpen;
    }
    const auto point = ports_.bench.dsp.restorePoint();
    if (point) {
        return std::nullopt;
    }
    return point.error() == dsp::DspBlocked::Loading
        ? Refusal::DspLoading
        : Refusal::DspUnavailable;
}

// uses-cert: stamp GOLD BBF6-6526-B425-81A4
AudioTestReport AudioTestRunner::run()
{
    AudioTestReport report;
    report.started = ports_.bench.clock.now();
    report.refused = refusal();
    const auto point = ports_.bench.dsp.restorePoint();
    if (!report.refused && point) {
        {
            const RestoreGuard back{ports_.bench, *point, report.restore};
            tryLines(report);
        }
        report.overall = overallOf(report);
    }
    report.finished = ports_.bench.clock.now();
    return report;
}

/// Why no further line may be tried.
// uses-cert: stamp GOLD 6EA2-41F3-33FF-67B7
std::optional<NotRunReason> AudioTestRunner::stopReason(
    core::Instant<core::ms> started, core::PowerEpoch epoch) const
{
    const svc::IAnalogStatus& analog = ports_.conditions.analog;
    if (!analog.analogOn() || analog.powerEpoch() != epoch) {
        return NotRunReason::PowerLost;
    }
    if (ports_.bench.clock.now() - started >= kWholeTestTimeout) {
        return NotRunReason::Deadline;
    }
    return std::nullopt;
}

/// A line during which the supply went is not judged.
// uses-cert: stamp GOLD 53ED-BC43-0A04-B5C6
void AudioTestRunner::tryLines(AudioTestReport& report) const
{
    const core::PowerEpoch epoch = ports_.conditions.analog.powerEpoch();
    for (std::size_t line = 0; line < kLineTests.size(); ++line) {
        if (const auto stop = stopReason(report.started, epoch)) {
            report.lines[line] = LineNotRun{*stop};
            continue;
        }
        report.lines[line] = kLineTests[line](ports_);
        const auto after = stopReason(report.started, epoch);
        if (after == NotRunReason::PowerLost) {
            report.lines[line] = LineNotRun{*after};
        }
    }
}

}  // namespace atest
