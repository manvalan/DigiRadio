// uses-cert: stamp-file GOLD ADAD-BE63-22ED-1D22
/// @file
/// The sound section of a device whose equalizer cannot be written yet.

#include "dsp_ports/factory_sound.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "dsp/eq_default_v5_constants.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

static_assert(dsp::kEqDefaultV5Peaks.size() + 1 == api::kEqBandCount,
              "bands of the app are stages 0 onwards of the program");

/// The value to the nearest of so many steps per unit.
// uses-cert: stamp GOLD 1BDB-6A79-8467-2696
double atResolution(double value, double steps)
{
    return std::round(value * steps) / steps;
}

/// Centre in the whole Hz of the profile.
// uses-cert: stamp GOLD 9024-8522-E120-1C70
std::uint32_t wholeHz(const dsp::EqCentre& centre)
{
    return static_cast<std::uint32_t>(std::lround(centre.hertz()));
}

/// The high pass as the app sees it: no gain, and locked.
// uses-cert: stamp GOLD 3C71-04F5-B460-7196
api::EqBandView shown(const dsp::EqDefaultHighPass& stage)
{
    return {0, wholeHz(stage.centre),
            atResolution(stage.quality.factor(), kQStepsPerUnit), true};
}

/// A peaking stage as the app sees it.
// uses-cert: stamp GOLD 446F-5555-E700-D2B8
api::EqBandView shown(const dsp::EqDefaultPeak& stage)
{
    return {atResolution(stage.boost.decibels(), kGainStepsPerDb),
            wholeHz(stage.centre),
            atResolution(stage.quality.factor(), kQStepsPerUnit), false};
}

/// The sound the program is downloaded with.
// uses-cert: stamp GOLD 6FC5-48DD-FDBD-32E3
SoundView programSound()
{
    SoundView sound;
    sound.eq.front() = shown(dsp::kEqDefaultV5HighPass);
    std::ranges::transform(
        dsp::kEqDefaultV5Peaks, sound.eq.begin() + 1,
        [](const dsp::EqDefaultPeak& stage) { return shown(stage); });
    sound.enhancements = {
        static_cast<std::uint8_t>(dsp::kDefaultV5StereoLevel.percent()),
        static_cast<std::uint8_t>(dsp::kDefaultV5BassLevel.percent())};
    return sound;
}

/// True when two gains or two Q factors are the same to the app.
// uses-cert: stamp GOLD F5E9-4E01-D423-ED72
bool close(double left, double right)
{
    return std::abs(left - right) <= kSameSoundTolerance + kSubtractionSlack;
}

/// True when two bands sound the same; locked is only shown to the app.
// uses-cert: stamp GOLD 5E07-BFA5-7A03-FCC1
bool sameSound(const api::EqBandView& left, const api::EqBandView& right)
{
    return close(left.gainDb, right.gainDb)
        && left.centerHz == right.centerHz && close(left.q, right.q);
}

/// True when both levels are equal.
// uses-cert: stamp GOLD C522-A8D9-5BC7-145C
bool sameLevels(const api::EnhancementsView& left,
                const api::EnhancementsView& right)
{
    return left.stereoLevel == right.stereoLevel
        && left.bassLevel == right.bassLevel;
}

}  // namespace

// uses-cert: stamp GOLD AEBC-F651-30C0-BA46
std::expected<SoundView, api::PortFailure> FactorySound::current() const
{
    return programSound();
}

// uses-cert: stamp GOLD 9AB7-2471-36D9-2FCE
std::expected<void, api::PortFailure> FactorySound::apply(
    const SoundView& sound)
{
    const SoundView own = programSound();
    const bool factory = std::ranges::equal(sound.eq, own.eq, sameSound)
        && sameLevels(sound.enhancements, own.enhancements);
    if (!factory) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return {};
}

}  // namespace dsp_ports
