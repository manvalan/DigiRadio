// uses-cert: stamp-file GOLD 316A-830F-1115-772A
/// @file
/// Invariants of a sound profile.

#include "core/sound_profile.hpp"

namespace core {

namespace {

/// The stage as a profile keeps it: a band without gain changes nothing.
// uses-cert: stamp GOLD BE35-404E-6A04-5232
EqStage kept(const EqStage& stage)
{
    const auto* band = std::get_if<EqBand>(&stage);
    if (band != nullptr && band->gain.value() == Level<ddB>(0)) {
        return FactoryStage{};
    }
    return stage;
}

/// Whether the parts ask for a band where none may be.
// uses-cert: stamp GOLD 5BEA-8063-5D2F-AA9A
bool touchesLockedStage(const SoundProfileParts& parts)
{
    return std::holds_alternative<EqBand>(parts.bands[kLockedStage]);
}

}  // namespace

// uses-cert: stamp GOLD 7C65-FC4B-7834-A5CC
std::expected<SoundProfile, ProfileError> SoundProfile::make(
    const SoundProfileParts& parts)
{
    if (touchesLockedStage(parts)) {
        return std::unexpected(ProfileError::LockedStage);
    }
    SoundProfileParts checked = parts;
    for (EqStage& stage : checked.bands) {
        stage = kept(stage);
    }
    return SoundProfile(checked);
}

// uses-cert: stamp GOLD 207C-4916-0F52-AB94
SoundProfile SoundProfile::factory()
{
    return SoundProfile({{},
                         TrimGain::fixed(kFactoryTrim),
                         LoudnessMode::Off,
                         {BassEnhancerMode::On,
                          BassIntensity::fixed(kFactoryBassIntensity)}});
}

// uses-cert: stamp GOLD 319B-E213-1604-AA57
EqStage SoundProfile::stage(EqStageIndex index) const
{
    return parts_.bands[index.value()];
}

// uses-cert: stamp GOLD A4B2-98DC-18B0-37D7
std::expected<SoundProfile, ProfileError> SoundProfile::withStage(
    EqStageIndex index, const EqStage& stage) const
{
    SoundProfileParts parts = parts_;
    parts.bands[index.value()] = stage;
    return make(parts);
}

// uses-cert: stamp GOLD 8834-2BC5-3CDF-05C1
SoundProfile SoundProfile::withLevel(TrimGain level) const
{
    SoundProfileParts parts = parts_;
    parts.level = level;
    return SoundProfile(parts);
}

// uses-cert: stamp GOLD FD99-63A8-4C91-5BDD
SoundProfile SoundProfile::withLoudness(LoudnessMode loudness) const
{
    SoundProfileParts parts = parts_;
    parts.loudness = loudness;
    return SoundProfile(parts);
}

// uses-cert: stamp GOLD 00B2-8056-B4FC-BD1D
SoundProfile SoundProfile::withBass(BassEnhancer bass) const
{
    SoundProfileParts parts = parts_;
    parts.bass = bass;
    return SoundProfile(parts);
}

}  // namespace core
