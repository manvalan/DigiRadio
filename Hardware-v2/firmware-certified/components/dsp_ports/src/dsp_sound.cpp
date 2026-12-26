// uses-cert: stamp-file GOLD 7238-9C30-C3F6-76A0
/// @file
/// Equalizer of the audio profile over the DSP task.

#include "dsp_ports/dsp_sound.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "api/api_constants.hpp"
#include "dsp/eq_constants.hpp"
#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/profile_mapping.hpp"

namespace dsp_ports {

static_assert(dsp::kEqFirstProfileStage + dsp::kEqProfileStages
                  == api::kEqBandCount,
              "the bands of the app are the stages of the profile");

namespace {

/// A wanted band as the app sees it.
// uses-cert: stamp GOLD 71FD-BAF0-302C-5BB4
api::EqBandView shown(const dsp::EqBandSetting& band)
{
    return {band.gainDb(),
            static_cast<std::uint32_t>(std::lround(band.centerHz())), band.q(),
            false};
}

}  // namespace

// uses-cert: stamp GOLD EEF0-B0DE-5C76-0098
std::expected<SoundView, api::PortFailure> DspSound::current() const
{
    const dsp::SoundSettings wanted = snapshot_.latest().sound;
    return factory_.current().transform([&wanted](SoundView sound) {
        // The first band is the fixed filter, not a stage of the curve.
        for (std::size_t band = dsp::kEqFirstProfileStage;
             band < sound.eq.size(); ++band) {
            if (const auto& stage = wanted.eq[band]) {
                sound.eq[band] = shown(*stage);
            }
        }
        return sound;
    });
}

// uses-cert: stamp GOLD 5E59-2AEF-441D-B7D3
std::expected<void, api::PortFailure> DspSound::apply(const SoundView& sound)
{
    return factory_.current()
        .and_then([this, &sound](SoundView fixed) {
            // What cannot change must be what the program has.
            fixed.eq.front() = sound.eq.front();
            fixed.enhancements = sound.enhancements;
            return factory_.apply(fixed);
        })
        .and_then([this, &sound] { return bandsOf(sound); })
        .and_then([this](const dsp::ProfileBands& bands) {
            return send(bands);
        });
}

/// The settings asked for the bands of the profile.
// uses-cert: stamp GOLD D0AB-17CF-2734-6BC4
std::expected<dsp::ProfileBands, api::PortFailure> DspSound::bandsOf(
    const SoundView& sound)
{
    dsp::ProfileBands bands;
    std::size_t band = dsp::kEqFirstProfileStage;
    for (dsp::EqStageSetting& stage : bands.stages) {
        const auto asked = settingOf(band, sound.eq[band]);
        if (!asked) {
            return std::unexpected(asked.error());
        }
        stage = *asked;
        ++band;
    }
    return bands;
}

/// None for a band sent as the program ships it.
// uses-cert: stamp GOLD E17F-6A0C-16B8-A468
std::expected<dsp::EqStageSetting, api::PortFailure> DspSound::settingOf(
    std::size_t band, const api::EqBandView& asked)
{
    SoundView probe = *factory_.current();
    probe.eq[band] = asked;
    if (factory_.apply(probe)) {
        return dsp::EqStageSetting{};
    }
    return dsp::EqBandSetting::make(asked.centerHz, asked.q, asked.gainDb)
        .transform([](const dsp::EqBandSetting& made) {
            return dsp::EqStageSetting{made};
        })
        .transform_error([](dsp::DspError /*cause*/) {
            return api::PortFailure::Rejected;
        });
}

/// Commands the change, unless it is what is wanted already.
// uses-cert: stamp GOLD 8B36-67E9-BEA3-00B3
std::expected<void, api::PortFailure> DspSound::send(
    const dsp::ProfileBands& bands)
{
    const dsp::SoundSettings wanted = snapshot_.latest().sound;
    if (std::equal(bands.stages.begin(), bands.stages.end(),
                   wanted.eq.begin() + dsp::kEqFirstProfileStage)) {
        return {};
    }
    return carryOut(mailbox_, dsp::ChangeFeature{bands}, kCurveCommandTimeout)
        .transform_error(portFailureOf);
}

}  // namespace dsp_ports
