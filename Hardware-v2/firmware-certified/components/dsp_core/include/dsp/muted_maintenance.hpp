// uses-cert: stamp-file GOLD 6645-E4A1-7B3A-7135
/// @file
/// Lending the chip without a pop.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/dsp_service.hpp"
#include "dsp/u14_ports.hpp"

namespace dsp {

/// Ramps the source to silence before the service lends the chip, whose reset
/// would otherwise be heard. Only for the task that owns the bus.
// uses-cert: stamp GOLD FB5B-CE16-46F2-4B9F
class MutedMaintenance final : public IDspMaintenance {
public:
    /// Uses the service and its controls, which must outlive this object.
    // uses-cert: stamp GOLD 79B8-6A62-CED0-6521
    MutedMaintenance(DspService& service, AudioControls& controls) noexcept
        : service_(service), controls_(controls) {}

    /// Mutes a running program, then takes the chip. A mute that fails does
    /// not stop it: the chip is reset anyway.
    [[nodiscard]] std::expected<void, DspError> beginMaintenance() override;

    /// Gives the chip back to the service.
    void endMaintenance() override;

private:
    DspService& service_;
    AudioControls& controls_;
};

}  // namespace dsp
