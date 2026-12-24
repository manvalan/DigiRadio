// uses-cert: stamp-file GOLD 7D18-3E1A-C256-8C0B
/// @file
/// Invariants of a sound profile.

#include "core/sound_profile.hpp"

namespace core {

namespace {

/// The stage as a profile keeps it: a band without gain changes nothing.
// uses-cert: stamp GOLD EE5F-2796-6B9C-1CE4
EqStage kept(const EqStage& stage)
{
    const auto* band = std::get_if<EqBand>(&stage);
    if (band != nullptr && band->gain.value() == Level<ddB>(0)) {
        return FactoryStage{};
    }
    return stage;
}

/// Whether the parts ask for a band where none may be.
// uses-cert: stamp GOLD 325D-4146-0E2F-D2ED
bool touchesLockedStage(const SoundProfileParts& parts)
{
    return std::holds_alternative<EqBand>(parts.bands[kLockedStage]);
}

}  // namespace

// uses-cert: stamp GOLD C56C-F62D-2A38-0E78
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

// uses-cert: stamp GOLD E859-703A-D18D-6B88
SoundProfile SoundProfile::factory()
{
    return SoundProfile({{},
                         TrimGain::fixed(kFactoryTrim),
                         LoudnessMode::Off,
                         {BassEnhancerMode::On,
                          BassIntensity::fixed(kFactoryBassIntensity)}});
}

// uses-cert: stamp GOLD 9A4A-9E5C-2C9B-B502
EqStage SoundProfile::stage(EqStageIndex index) const
{
    return parts_.bands[index.value()];
}

// uses-cert: stamp GOLD 3C0F-29CD-7067-C322
std::expected<SoundProfile, ProfileError> SoundProfile::withStage(
    EqStageIndex index, const EqStage& stage) const
{
    SoundProfileParts parts = parts_;
    parts.bands[index.value()] = stage;
    return make(parts);
}

// uses-cert: stamp GOLD 35FF-4B0F-44B3-6208
SoundProfile SoundProfile::withLevel(TrimGain level) const
{
    SoundProfileParts parts = parts_;
    parts.level = level;
    return SoundProfile(parts);
}

// uses-cert: stamp GOLD BE20-B7CE-7F09-042D
SoundProfile SoundProfile::withLoudness(LoudnessMode loudness) const
{
    SoundProfileParts parts = parts_;
    parts.loudness = loudness;
    return SoundProfile(parts);
}

// uses-cert: stamp GOLD 5198-B42D-0B91-AC19
SoundProfile SoundProfile::withBass(BassEnhancer bass) const
{
    SoundProfileParts parts = parts_;
    parts.bass = bass;
    return SoundProfile(parts);
}

}  // namespace core
