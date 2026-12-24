// uses-cert: stamp-file GOLD 99B9-BCE6-9323-F505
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
// uses-cert: stamp GOLD ED1F-8F8C-FED0-1002
double atResolution(double value, double steps)
{
    return std::round(value * steps) / steps;
}

/// Centre in the whole Hz of the profile.
// uses-cert: stamp GOLD EF21-AA9F-B8A3-31A1
std::uint32_t wholeHz(const dsp::EqCentre& centre)
{
    return static_cast<std::uint32_t>(std::lround(centre.hertz()));
}

/// The high pass as the app sees it: no gain, and locked.
// uses-cert: stamp GOLD 41D5-D0A2-14DD-3806
api::EqBandView shown(const dsp::EqDefaultHighPass& stage)
{
    return {0, wholeHz(stage.centre),
            atResolution(stage.quality.factor(), kQStepsPerUnit), true};
}

/// A peaking stage as the app sees it.
// uses-cert: stamp GOLD 4C46-556B-6839-C477
api::EqBandView shown(const dsp::EqDefaultPeak& stage)
{
    return {atResolution(stage.boost.decibels(), kGainStepsPerDb),
            wholeHz(stage.centre),
            atResolution(stage.quality.factor(), kQStepsPerUnit), false};
}

/// The sound the program is downloaded with.
// uses-cert: stamp GOLD 34C7-2708-6CFD-B00F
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
// uses-cert: stamp GOLD DFC1-065C-6B76-283D
bool close(double left, double right)
{
    return std::abs(left - right) <= kSameSoundTolerance + kSubtractionSlack;
}

/// True when two bands sound the same; locked is only shown to the app.
// uses-cert: stamp GOLD 8B54-0D85-772F-0A32
bool sameSound(const api::EqBandView& left, const api::EqBandView& right)
{
    return close(left.gainDb, right.gainDb)
        && left.centerHz == right.centerHz && close(left.q, right.q);
}

/// True when both levels are equal.
// uses-cert: stamp GOLD 6D71-DC61-C624-5093
bool sameLevels(const api::EnhancementsView& left,
                const api::EnhancementsView& right)
{
    return left.stereoLevel == right.stereoLevel
        && left.bassLevel == right.bassLevel;
}

}  // namespace

// uses-cert: stamp GOLD 4429-5756-0DD3-B816
std::expected<SoundView, api::PortFailure> FactorySound::current() const
{
    return programSound();
}

// uses-cert: stamp GOLD A4EF-71C9-17DE-94F7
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
