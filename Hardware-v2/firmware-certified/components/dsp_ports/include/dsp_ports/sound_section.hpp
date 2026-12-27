// uses-cert: stamp-file GOLD 7C14-CF50-84AE-0D99
/// @file
/// Equalizer and enhancements of the audio profile, as a part of its own.
#pragma once

#include <array>
#include <chrono>
#include <expected>

#include "api/api_constants.hpp"
#include "api/audio_views.hpp"
#include "api/port_failure.hpp"

namespace dsp_ports {

/// The sound of the profile: the bands the app shows and the levels of the
/// enhancements.
// uses-cert: stamp GOLD 7BD8-222D-955D-2747
struct SoundView {
    /// Bands, in order: band i is stage i of the program's EQ block.
    std::array<api::EqBandView, api::kEqBandCount> eq{};
    /// Enhancements.
    api::EnhancementsView enhancements;
};

/// Who owns equalizer and enhancements of the running program.
// uses-cert: stamp GOLD A672-307D-010F-2AA8
class ISoundSection {
public:
    /// Sections are not destroyed through this interface's owner.
    virtual ~ISoundSection() = default;

    /// The sound in use.
    [[nodiscard]] virtual std::expected<SoundView, api::PortFailure>
    current() const = 0;

    /// Makes this the sound in use, or Rejected for one the section cannot
    /// make. The locked mark is not read. A section that commands a change
    /// looks for it that long after a command that answers late.
    [[nodiscard]] virtual std::expected<void, api::PortFailure> apply(
        const SoundView& sound, std::chrono::milliseconds patience) = 0;
};

}  // namespace dsp_ports
