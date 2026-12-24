// uses-cert: stamp-file GOLD 51EC-0B66-1E36-B1A1
/// @file
/// How one source sounds: equalizer, level, loudness and bass enhancer.
#pragma once

#include <array>
#include <cstdint>
#include <expected>

#include "core/bounded.hpp"
#include "core/eq_stage.hpp"
#include "core/profile_ranges.hpp"
#include "core/quantity.hpp"

namespace core {

/// Level of a source relative to the calibration of its input.
using TrimGain = Bounded<Level<ddB>, TrimGainRange>;

/// Scale of the bass intensity compiled in the program.
using BassIntensity = Bounded<Ratio<percent>, BassIntensityRange>;

/// Whether the loudness follows the volume.
enum class LoudnessMode : std::uint8_t { Off, On };

/// Whether the bass enhancer works.
enum class BassEnhancerMode : std::uint8_t { Off, On };

/// Setting of the bass enhancer.
// uses-cert: stamp GOLD BE43-69B1-4DF4-C844
struct BassEnhancer {
    /// Off or on.
    BassEnhancerMode mode;
    /// How strong it is when on.
    BassIntensity intensity;

    /// Same setting.
    [[nodiscard]] bool operator==(const BassEnhancer&) const noexcept =
        default;
};

/// The parts of a profile, not yet checked as a whole.
// uses-cert: stamp GOLD BFAE-1040-C935-14AF
struct SoundProfileParts {
    /// The stages of the equalizer, first to last.
    std::array<EqStage, kEqStageCount> bands;
    /// Level of the source.
    TrimGain level;
    /// Loudness.
    LoudnessMode loudness;
    /// Bass enhancer.
    BassEnhancer bass;

    /// Same parts.
    [[nodiscard]] bool operator==(const SoundProfileParts&) const = default;
};

/// Why a profile is refused.
enum class ProfileError : std::uint8_t { LockedStage };

/// A valid profile: the locked stage is the one of the program, and a band
/// without gain is the factory stage.
// uses-cert: stamp GOLD 72BD-12B7-11D6-1143
class SoundProfile {
public:
    /// The profile of those parts, or why they are refused.
    [[nodiscard]] static std::expected<SoundProfile, ProfileError> make(
        const SoundProfileParts& parts);

    /// The profile that sounds like the program alone.
    [[nodiscard]] static SoundProfile factory();

    /// What the stage holds.
    [[nodiscard]] EqStage stage(EqStageIndex index) const;

    /// Level of the source.
    // uses-cert: stamp GOLD 6C2F-BF6B-8CD4-3EA1
    [[nodiscard]] TrimGain level() const { return parts_.level; }

    /// Loudness.
    // uses-cert: stamp GOLD 1279-3849-4DBB-C41E
    [[nodiscard]] LoudnessMode loudness() const { return parts_.loudness; }

    /// Bass enhancer.
    // uses-cert: stamp GOLD 86DE-9EAC-FFAF-2BF5
    [[nodiscard]] BassEnhancer bass() const { return parts_.bass; }

    /// This profile with another stage, unless that stage is locked.
    [[nodiscard]] std::expected<SoundProfile, ProfileError> withStage(
        EqStageIndex index, const EqStage& stage) const;

    /// This profile at another level.
    [[nodiscard]] SoundProfile withLevel(TrimGain level) const;

    /// This profile with another loudness.
    [[nodiscard]] SoundProfile withLoudness(LoudnessMode loudness) const;

    /// This profile with another bass setting.
    [[nodiscard]] SoundProfile withBass(BassEnhancer bass) const;

    /// Same sound.
    [[nodiscard]] bool operator==(const SoundProfile&) const = default;

private:
    // uses-cert: stamp GOLD BF86-7DC4-2FCE-4DE4
    explicit SoundProfile(const SoundProfileParts& parts) : parts_(parts) {}

    SoundProfileParts parts_;
};

}  // namespace core
