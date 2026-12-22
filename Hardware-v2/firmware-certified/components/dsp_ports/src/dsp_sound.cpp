// uses-cert: stamp-file GOLD EEE7-F80D-DF1B-1FC0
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
// uses-cert: stamp GOLD 8655-11B0-8E34-BDE0
api::EqBandView shown(const dsp::EqBandSetting& band)
{
    return {band.gainDb(),
            static_cast<std::uint32_t>(std::lround(band.centerHz())), band.q(),
            false};
}

}  // namespace

// uses-cert: stamp GOLD 4754-F6D9-709E-A5FB
std::expected<SoundView, api::PortFailure> DspSound::current() const
{
    const dsp::SoundSettings wanted = snapshot_.latest().sound;
    return factory_.current().transform([&wanted](SoundView sound) {
        for (std::size_t band = 0; band < sound.eq.size(); ++band) {
            if (const auto& stage = wanted.eq[band]) {
                sound.eq[band] = shown(*stage);
            }
        }
        return sound;
    });
}

// uses-cert: stamp GOLD 1B0D-EF8F-1D4A-3E1D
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
// uses-cert: stamp GOLD 191D-01A5-A66B-0CC2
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
// uses-cert: stamp GOLD 17B1-86F9-2D5F-BDEA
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
// uses-cert: stamp GOLD D73C-9BE3-EEBA-2CF3
std::expected<void, api::PortFailure> DspSound::send(
    const dsp::ProfileBands& bands)
{
    const dsp::SoundSettings wanted = snapshot_.latest().sound;
    if (std::equal(bands.stages.begin(), bands.stages.end(),
                   wanted.eq.begin() + dsp::kEqFirstProfileStage)) {
        return {};
    }
    return carryOut(mailbox_, dsp::ChangeFeature{bands}, kSoundCommandTimeout)
        .transform_error(portFailureOf);
}

}  // namespace dsp_ports
