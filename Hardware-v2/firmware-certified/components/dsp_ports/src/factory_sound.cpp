// uses-cert: stamp-file GOLD 8739-FA0E-5CE9-951F
/// @file
/// The sound section of a device whose equalizer cannot be written yet.

#include "dsp_ports/factory_sound.hpp"

#include <algorithm>

#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

/// True when two bands sound the same; locked is only shown to the app.
// uses-cert: stamp GOLD 9B6F-499A-A98D-7E06
bool sameSound(const api::EqBandView& left, const api::EqBandView& right)
{
    return left.gainDb == right.gainDb && left.centerHz == right.centerHz
        && left.q == right.q;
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

// uses-cert: stamp GOLD DB13-FD41-228D-EA33
std::expected<SoundView, api::PortFailure> FactorySound::current() const
{
    return SoundView{kV5EqBands, kV5Enhancements};
}

// uses-cert: stamp GOLD 695C-CE8B-495A-687C
std::expected<void, api::PortFailure> FactorySound::apply(
    const SoundView& sound)
{
    const bool factory =
        std::ranges::equal(sound.eq, kV5EqBands, sameSound)
        && sameLevels(sound.enhancements, kV5Enhancements);
    if (!factory) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return {};
}

}  // namespace dsp_ports
