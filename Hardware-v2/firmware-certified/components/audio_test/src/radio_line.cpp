// uses-cert: stamp-file GOLD 7C07-E53C-246D-DB3C
/// @file
/// L1: from the tuner to the DSP.

#include "atest/lines.hpp"
#include "atest/source_guard.hpp"
#include "atest/verdict.hpp"

namespace atest {

namespace {

/// A command of the tuner as a step.
// uses-cert: stamp GOLD A4BD-99D1-FB29-A916
Step toneStep(const std::expected<void, radio_api::ToneSourceError>& done)
{
    return done.transform_error([](radio_api::ToneSourceError /*cause*/) {
        return LineResult{LineFail{FailReason::SourceError}};
    });
}

/// The tone on, heard by the radio meter.
// uses-cert: stamp GOLD D54C-E8C6-620D-4C9B
Measured toneOn(const AudioTestPorts& ports)
{
    return toneStep(ports.sources.radio.start(
                        kRadioToneHz, kRadioToneAmplitude))
        .and_then([&ports] {
            return measureAfter(
                ports.bench, kRadioMeter, kSettleAfterSource);
        });
}

/// The same meter with the tone silenced.
// uses-cert: stamp GOLD 24F3-E954-EC43-B7C9
Contrasted against(const AudioTestPorts& ports, dsp::StereoLevel on)
{
    return toneStep(ports.sources.radio.mute(radio_api::ToneMute::Muted))
        .and_then([&ports] {
            return measureAfter(
                ports.bench, kRadioMeter, kSettleAfterSource);
        })
        .transform([on](dsp::StereoLevel muted) {
            return Contrast{on, muted};
        });
}

}  // namespace

// uses-cert: stamp GOLD CBA6-D5A4-BB1E-6DAF
LineResult runRadioLine(const AudioTestPorts& ports)
{
    const SourceGuard quiet{[&ports] { ports.sources.radio.stop(); }};
    const Contrasted measured =
        dspStep(ports.bench.dsp.setOutputMute(dsp::MuteState::Muted))
            .and_then([&ports] { return toneOn(ports); })
            .and_then([&ports](dsp::StereoLevel on) {
                return against(ports, on);
            });
    return judge(measured, kOnRadio);
}

}  // namespace atest
