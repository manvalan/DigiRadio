// uses-cert: stamp-file GOLD 4D10-0924-5BDE-ABA3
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
// uses-cert: stamp GOLD DE10-EB83-5188-C1E9
class MutedMaintenance final : public IDspMaintenance {
public:
    /// Uses the service and its controls, which must outlive this object.
    // uses-cert: stamp GOLD 79B8-6A62-CED0-6521
    MutedMaintenance(DspService& service, AudioControls& controls) noexcept
        : service_(service), controls_(controls) {}

    /// Silences a running program, then takes the chip. A silence that fails
    /// does not stop it: the chip is reset anyway.
    [[nodiscard]] std::expected<void, DspError> beginMaintenance() override;

    /// Gives the chip back to the service.
    void endMaintenance() override;

private:
    DspService& service_;
    AudioControls& controls_;
};

}  // namespace dsp
