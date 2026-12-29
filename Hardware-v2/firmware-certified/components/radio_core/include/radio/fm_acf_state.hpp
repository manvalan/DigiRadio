// uses-cert: stamp-file GOLD 6202-D4BD-FE76-0B67
/// @file
/// State of the FM soft mute, high cut and blend, read from the
/// FM_ACF_STATUS reply (AN649 Rev. 2.0 pp. 33-35).
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// Whether an automatic function acts on the audio now (its STATE flag).
enum class AcfActivity : std::uint8_t { Idle, Active };

/// Whether an automatic function has reached its target (its CONV flag).
enum class AcfConvergence : std::uint8_t { Settling, Settled };

/// Whether the chip hears the 19 kHz stereo pilot.
enum class StereoPilot : std::uint8_t { Absent, Present };

/// Stereo separation of the blend: 0 % is mono, 100 % full stereo.
using StereoSeparation = core::Ratio<core::percent>;

/// What one automatic function does.
// uses-cert: stamp GOLD AF46-F30E-1C4F-CE22
struct AcfFunctionState {
    /// Acting or not.
    AcfActivity activity{AcfActivity::Idle};
    /// At its target or still moving.
    AcfConvergence convergence{AcfConvergence::Settling};

    /// Same activity and convergence.
    [[nodiscard]] constexpr bool operator==(
        const AcfFunctionState&) const noexcept = default;
};

/// What FM_ACF_STATUS says about the audio of the tuned channel.
// uses-cert: stamp GOLD B89E-53CA-3C6D-2175
struct FmAcfState {
    /// The soft mute.
    AcfFunctionState softMute{};
    /// The high cut.
    AcfFunctionState highCut{};
    /// The stereo to mono blend.
    AcfFunctionState blend{};
    /// Attenuation of the soft mute.
    core::Level<core::dB> attenuation{0};
    /// Audio cut-off of the high cut.
    core::Frequency<core::Hz> highCutFrequency{0};
    /// The stereo pilot.
    StereoPilot pilot{StereoPilot::Absent};
    /// Separation the blend leaves.
    StereoSeparation separation{0};

    /// Same state.
    [[nodiscard]] constexpr bool operator==(
        const FmAcfState&) const noexcept = default;
};

/// Reads a FM_ACF_STATUS reply. NotReady or CommandRejected as the status
/// says; BadReply when the payload ends before STBLEND or HIGHCUT or
/// STBLEND are outside the ranges of AN649.
[[nodiscard]] RadioResult<FmAcfState> parseFmAcf(
    const SiReply& reply) noexcept;

}  // namespace radio
