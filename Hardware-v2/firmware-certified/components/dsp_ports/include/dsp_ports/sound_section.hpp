// uses-cert: stamp-file GOLD 6B6A-E677-D451-2A2F
/// @file
/// Equalizer and enhancements of the audio profile, as a part of its own.
#pragma once

#include <array>
#include <expected>

#include "api/api_constants.hpp"
#include "api/audio_views.hpp"
#include "api/port_failure.hpp"

namespace dsp_ports {

/// The sound of the profile: the bands the app shows and the levels of the
/// enhancements.
// uses-cert: stamp GOLD C5F9-B23A-5586-8662
struct SoundView {
    /// Bands, in order: band i is stage i of the program's EQ block.
    std::array<api::EqBandView, api::kEqBandCount> eq{};
    /// Enhancements.
    api::EnhancementsView enhancements;
};

/// Who owns equalizer and enhancements of the running program.
// uses-cert: stamp GOLD 3805-5A15-A473-A66B
class ISoundSection {
public:
    /// Sections are not destroyed through this interface's owner.
    virtual ~ISoundSection() = default;

    /// The sound in use.
    [[nodiscard]] virtual std::expected<SoundView, api::PortFailure>
    current() const = 0;

    /// Makes this the sound in use, or Rejected for one the section cannot
    /// make. The locked mark is not read.
    [[nodiscard]] virtual std::expected<void, api::PortFailure> apply(
        const SoundView& sound) = 0;
};

}  // namespace dsp_ports
