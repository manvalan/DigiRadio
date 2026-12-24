// uses-cert: stamp-file GOLD 956E-C7B8-EE78-FC22
/// @file
/// The sound section of a device whose equalizer cannot be written yet.
#pragma once

#include <expected>

#include "dsp_ports/sound_section.hpp"

namespace dsp_ports {

/// Shows the sound the program is downloaded with and refuses any other. It
/// commands nothing.
// uses-cert: stamp GOLD 6B0A-53BF-A4AD-B919
class FactorySound final : public ISoundSection {
public:
    /// Always the sound of the program.
    [[nodiscard]] std::expected<SoundView, api::PortFailure> current()
        const override;

    /// Accepts the sound current() gives, locked marks aside and gains and Q
    /// within 0.01, and changes nothing; any other is Rejected.
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const SoundView& sound) override;
};

}  // namespace dsp_ports
