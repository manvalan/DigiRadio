// uses-cert: stamp-file GOLD 5903-CB92-1524-4AD4
/// @file
/// The sound section of a device whose equalizer cannot be written yet.
#pragma once

#include <expected>

#include "dsp_ports/sound_section.hpp"

namespace dsp_ports {

/// Shows the sound the program is downloaded with and refuses any other. It
/// commands nothing.
// uses-cert: stamp GOLD 0A64-73C2-A8D0-A751
class FactorySound final : public ISoundSection {
public:
    /// Always the sound of the program.
    [[nodiscard]] std::expected<SoundView, api::PortFailure> current()
        const override;

    /// Accepts the sound current() gives, locked marks aside and gains and Q
    /// within 0.01, and changes nothing; any other is Rejected. With nothing
    /// commanded, the patience is not used.
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const SoundView& sound, std::chrono::milliseconds patience) override;
};

}  // namespace dsp_ports
