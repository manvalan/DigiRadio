// uses-cert: stamp-file GOLD A420-03FC-C888-D3D8
/// @file
/// The analog side of the board, as the radio asks about it.
#pragma once

#include <cstdint>

#include "boot/clock.hpp"
#include "platform/analog_gate.hpp"
#include "radio/analog_state.hpp"

namespace radio_shell {

/// Reads the analog gate. It only asks: it never powers the domain.
// uses-cert: stamp GOLD BE98-3B6A-68ED-27FC
class RailsRadioAnalog final : public radio::IAnalogState {
public:
    /// The clock is the one the domain was powered on; both outlive this.
    RailsRadioAnalog(const platform::AnalogGate& gate,
                     const boot::IClock& clock) noexcept;

    /// True while the analog pins may be used: on, settled, not floated.
    [[nodiscard]] bool analogOn() const override;

    /// Power-ons of the domain since boot.
    [[nodiscard]] std::uint32_t powerCycles() const override;

private:
    const platform::AnalogGate& gate_;
    const boot::IClock& clock_;
};

}  // namespace radio_shell
