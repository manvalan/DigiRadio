// uses-cert: stamp-file GOLD 41B8-B218-8549-7845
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
// uses-cert: stamp GOLD FCD9-14EA-C875-75E8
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
// uses-cert: stamp GOLD 1A16-F747-B25D-6C98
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
// uses-cert: stamp GOLD 0266-2C07-B8E1-0EFF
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
    // uses-cert: stamp GOLD 435D-B3F8-0F1D-E9E5
    [[nodiscard]] TrimGain level() const { return parts_.level; }

    /// Loudness.
    // uses-cert: stamp GOLD BA6B-8322-229A-41F4
    [[nodiscard]] LoudnessMode loudness() const { return parts_.loudness; }

    /// Bass enhancer.
    // uses-cert: stamp GOLD E7E9-80F8-3A02-D805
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
    // uses-cert: stamp GOLD A994-D783-86F5-D2E4
    explicit SoundProfile(const SoundProfileParts& parts) : parts_(parts) {}

    SoundProfileParts parts_;
};

}  // namespace core
