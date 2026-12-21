// uses-cert: stamp-file GOLD 5910-8827-9A0E-F947
/// @file
/// The sound section of a device whose equalizer cannot be written yet.
#pragma once

#include <expected>

#include "dsp_ports/sound_section.hpp"

namespace dsp_ports {

/// Shows the sound the program is downloaded with and refuses any other. It
/// commands nothing.
// uses-cert: stamp GOLD A9D9-C3FC-E2AD-F343
class FactorySound final : public ISoundSection {
public:
    /// Always the sound of the program.
    [[nodiscard]] std::expected<SoundView, api::PortFailure> current()
        const override;

    /// Accepts the sound current() gives, locked marks aside, and changes
    /// nothing; any other is Rejected.
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const SoundView& sound) override;
};

}  // namespace dsp_ports
