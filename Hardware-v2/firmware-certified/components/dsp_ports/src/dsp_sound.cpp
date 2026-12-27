// uses-cert: stamp-file GOLD 40DB-4FAE-5AF3-634B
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

/// Whether the bands of the profile are the wanted ones.
// uses-cert: stamp GOLD E8CA-4731-4606-5A0C
bool wants(
    const dsp::SoundSettings& sound, const dsp::ProfileBands& bands)
{
    return std::equal(bands.stages.begin(), bands.stages.end(),
                      sound.eq.begin() + dsp::kEqFirstProfileStage);
}

/// Whether a running chip holds them, as last published.
// uses-cert: stamp GOLD 02E5-5AED-FB4E-BAF4
bool holds(
    const dsp::AudioSnapshot& snapshot, const dsp::ProfileBands& bands)
{
    const dsp::DspSnapshot status = snapshot.latest();
    return status.state == dsp::DspState::Running
        && wants(status.sound, bands);
}

}  // namespace

// uses-cert: stamp GOLD 1699-F68C-7B00-BC27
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

// uses-cert: stamp GOLD 2202-AA28-CF43-793B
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
// uses-cert: stamp GOLD 5B6D-A85B-A899-1DFB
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
// uses-cert: stamp GOLD A7A3-B810-903E-72F4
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
// uses-cert: stamp GOLD DAB9-013C-1E84-B481
std::expected<void, api::PortFailure> DspSound::send(
    const dsp::ProfileBands& bands)
{
    if (wants(snapshot_.latest().sound, bands)) {
        return {};
    }
    return carryOutAndConfirm(mailbox_, dsp::ChangeFeature{bands},
        kCurveCommandTimeout,
        {[this, &bands] { return holds(snapshot_, bands); },
         kProfileCurveConfirmTimeout})
        .transform_error(portFailureOf);
}

}  // namespace dsp_ports
