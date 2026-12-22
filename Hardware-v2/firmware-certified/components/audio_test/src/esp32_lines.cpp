// uses-cert: stamp-file GOLD 3DEC-F07D-61C3-9D5A
/// @file
/// L3 and L4: between the DSP and the ESP32.

#include "atest/lines.hpp"
#include "atest/verdict.hpp"

namespace atest {

namespace {

/// The result of a probe that failed.
// uses-cert: stamp GOLD AB91-9091-6D5D-5E2B
LineResult resultOf(const aio::ProbeFail& fail)
{
    switch (fail.why) {
    case aio::I2sProbeFailure::Silent:
    case aio::I2sProbeFailure::OneChannelSilent:
        return LineFail{FailReason::I2sSilent};
    case aio::I2sProbeFailure::WrongFrequency:
        return LineFail{FailReason::BelowThreshold};
    case aio::I2sProbeFailure::OpenFailed:
    case aio::I2sProbeFailure::NoClock:
    case aio::I2sProbeFailure::IoFailed:
        break;
    }
    return LineFail{FailReason::SourceError};
}

/// The result of a probe that could not be tried.
// uses-cert: stamp GOLD 63DE-7E95-B3D1-30EE
LineResult resultOf(const aio::ProbeNotRun& skipped)
{
    switch (skipped.why) {
    case aio::I2sProbeSkip::OptionOff:
        return LineNotRun{NotRunReason::I2sOptionOff};
    case aio::I2sProbeSkip::DspNotRunning:
        return LineNotRun{NotRunReason::DspNotRunning};
    case aio::I2sProbeSkip::Busy:
        break;
    }
    return LineNotRun{NotRunReason::Busy};
}

/// The verdict of a listen, with the levels at the tone when it heard it.
// uses-cert: stamp GOLD C790-397A-DA90-2E2A
struct Heard {
    /// What was measured.
    const std::optional<aio::ToneReading>& reading;

    // uses-cert: stamp GOLD 218D-6E42-B09D-C170
    LineResult operator()(const aio::ProbePass& /*pass*/) const
    {
        if (!reading) {
            return LinePass{};
        }
        return LinePass{
            Contrast{{reading->tone.left, reading->tone.right}}};
    }

    // uses-cert: stamp GOLD E83E-D9CF-23D8-7F8C
    LineResult operator()(const aio::ProbeFail& fail) const
    {
        return resultOf(fail);
    }

    // uses-cert: stamp GOLD 7F4F-3EB6-C3EF-1C88
    LineResult operator()(const aio::ProbeNotRun& skipped) const
    {
        return resultOf(skipped);
    }
};

/// Why the send did not happen, or nothing.
// uses-cert: stamp GOLD BD67-F59A-4555-817D
Step sent(const aio::PlayOutcome& outcome)
{
    if (const auto* fail = std::get_if<aio::ProbeFail>(&outcome)) {
        return std::unexpected(resultOf(*fail));
    }
    if (const auto* skipped = std::get_if<aio::ProbeNotRun>(&outcome)) {
        return std::unexpected(resultOf(*skipped));
    }
    return {};
}

/// The input read while the ESP32 plays. The armed measure is always
/// collected, so that the probe is free again.
// uses-cert: stamp GOLD 364E-1001-9A27-A372
Measured heardByDsp(const AudioTestPorts& ports)
{
    const auto armed = ports.bench.dsp.arm(
        {kEsp32Meter, kOneKilohertzSpread, kEsp32ProbeDelay});
    if (!armed) {
        return std::unexpected(dspResult(armed.error()));
    }
    const Step played =
        sent(ports.sources.i2s.play(kEsp32Tone, kEsp32ToneTime));
    const auto heard = ports.bench.dsp.collect(*armed, kProbeTimeout);
    return played.and_then([&heard] {
        return Measured{heard.transform_error(dspResult)};
    });
}

/// The programme's signal and the muted speaker: a silent input to compare
/// with, then the tone of the ESP32.
// uses-cert: stamp GOLD 05FA-E743-2EC2-A148
Contrasted measureInput(const AudioTestPorts& ports)
{
    return dspStep(ports.bench.dsp.setOutputMute(dsp::MuteState::Muted))
        .and_then([&ports] {
            return dspStep(ports.bench.dsp.setTestSignal(
                dsp::TestSignal::Programme));
        })
        .and_then([&ports] {
            return measureAfter(
                ports.bench, kEsp32Meter, kSettleAfterDsp);
        })
        .and_then([&ports](dsp::StereoLevel muted) {
            return heardByDsp(ports).transform(
                [muted](dsp::StereoLevel on) {
                    return Contrast{on, muted};
                });
        });
}

}  // namespace

// uses-cert: stamp GOLD 12C1-F218-2C61-D163
LineResult runDspToEsp32Line(const AudioTestPorts& ports)
{
    if (!ports.sources.espI2s.enabled()) {
        return LineNotRun{NotRunReason::I2sOptionOff};
    }
    const Step ready =
        dspStep(ports.bench.dsp.setOutputMute(dsp::MuteState::Muted))
            .and_then([&ports] {
                return dspStep(ports.bench.dsp.setTestSignal(
                    dsp::TestSignal::Tone));
            });
    if (!ready) {
        return ready.error();
    }
    ports.bench.wait.wait(kSettleAfterDsp);
    const aio::ListenReport report =
        ports.sources.i2s.listen(kDspToneAtEsp32);
    return std::visit(Heard{report.reading}, report.outcome);
}

// uses-cert: stamp GOLD E10A-51BB-227E-D07E
LineResult runEsp32ToDspLine(const AudioTestPorts& ports)
{
    if (!ports.sources.espI2s.enabled()) {
        return LineNotRun{NotRunReason::I2sOptionOff};
    }
    return judge(measureInput(ports), kOnEsp32Input);
}

}  // namespace atest
