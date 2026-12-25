// uses-cert: stamp-file GOLD C6D1-FDD1-6607-82DA
/// @file
/// Power, correction and delay of an output.

#include "dsp_ports/outputs_adapter.hpp"

#include <cstddef>
#include <span>
#include <vector>

#include "dsp/imported_biquad.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

/// The words of the numbers kept; they were accepted when they were taken.
// uses-cert: stamp GOLD AF6F-DC5D-DB73-9711
std::optional<dsp::SpeakerCorrection> wordsOf(
    dsp::MixerOutput output, const dsp::ImportedCorrection& imported)
{
    std::vector<dsp::BiquadCoeffs> stages;
    const std::size_t count = dsp::correctionStages(output).value();
    for (std::size_t at = 0; at < count; ++at) {
        const auto words = dsp::importCoeffs(imported[at]);
        if (!words) {
            return std::nullopt;
        }
        stages.push_back(*words);
    }
    const auto made = dsp::SpeakerCorrection::make(output, stages);
    return made ? std::optional{*made} : std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD C32B-5B9F-0BD2-BCFB
api::OutputView OutputsAdapter::view(dsp::MixerOutput output) const
{
    const dsp::OutputSettings settings = kept(output);
    return {output, playingOf(desk_).scene.output(output).power,
            settings.correction, settings.delay};
}

// uses-cert: stamp GOLD F8AE-E90B-0C78-3B88
Answer OutputsAdapter::apply(
    dsp::MixerOutput output, const api::OutputChange& change)
{
    const Answer ready = readyOf(desk_);
    if (!ready) {
        return ready;
    }
    const dsp::OutputSettings was = kept(output);
    const Answer done =
        load(change)
            .and_then([this, output, &change] {
                return keep(output, change);
            })
            .and_then([this, output, &change] {
                return power(output, change);
            });
    if (!done && (change.correction || change.delay)) {
        putBack(output, was);
    }
    return done;
}

// uses-cert: stamp GOLD 3954-84CA-1133-6014
dsp::OutputSettings OutputsAdapter::kept(dsp::MixerOutput output) const
{
    const auto held = settings_.load(placeOf(output));
    return held && *held ? **held : dsp::flatOutputSettings();
}

// uses-cert: stamp GOLD 42F3-AA2E-96A9-642E
Answer OutputsAdapter::correct(const dsp::SpeakerCorrection& words)
{
    return sendToDesk(desk_,
        dsp::mixer::MixCommand{dsp::mixer::LoadCorrection{words}},
        kCorrectionCommandTimeout);
}

// uses-cert: stamp GOLD EC92-D02C-7D1B-5C33
Answer OutputsAdapter::delayBy(std::chrono::milliseconds time)
{
    const auto delay = dsp::ToslinkDelay::make(time);
    if (!delay) {
        return std::unexpected(api::SoundRefusal::OutOfRange);
    }
    return sendToDesk(desk_,
        dsp::PathCommand{dsp::SetToslinkDelay{*delay}},
        kSoundCommandTimeout);
}

// uses-cert: stamp GOLD D300-3055-4DB6-F247
Answer OutputsAdapter::load(const api::OutputChange& change)
{
    Answer done;
    if (change.correction) {
        done = correct(change.correction->words);
    }
    if (done && change.delay) {
        done = delayBy(change.delay->time());
    }
    return done;
}

// uses-cert: stamp GOLD 4258-A164-D7A8-9ACE
Answer OutputsAdapter::power(
    dsp::MixerOutput output, const api::OutputChange& change)
{
    if (!change.power) {
        return {};
    }
    return sendToDesk(desk_,
        dsp::mixer::MixCommand{dsp::mixer::EditScene{
            {dsp::mixer::scene::SetOutputPower{output, *change.power}}}},
        kSceneCommandTimeout);
}

// uses-cert: stamp GOLD 053B-D3B0-A084-AF9E
Answer OutputsAdapter::keep(
    dsp::MixerOutput output, const api::OutputChange& change)
{
    if (!change.correction && !change.delay) {
        return {};
    }
    dsp::OutputSettings now = kept(output);
    if (change.correction) {
        now.correction = change.correction->imported;
    }
    if (change.delay) {
        now.delay = change.delay->time();
    }
    if (!settings_.save(placeOf(output), now)) {
        return std::unexpected(api::SoundRefusal::StoreFailed);
    }
    return {};
}

/// The chip and the record as they were, as far as they take it.
// uses-cert: stamp GOLD BD27-451E-7DE9-5F5A
void OutputsAdapter::putBack(
    dsp::MixerOutput output, const dsp::OutputSettings& was)
{
    if (const auto words = wordsOf(output, was.correction)) {
        static_cast<void>(correct(*words));
    }
    if (output == dsp::MixerOutput::Toslink) {
        static_cast<void>(delayBy(was.delay));
    }
    static_cast<void>(settings_.save(placeOf(output), was));
}

}  // namespace dsp_ports
