// uses-cert: stamp-file GOLD 6FD1-8A2D-2CF2-1447
/// @file
/// The power of the optical transmitter over the ADAU registers.
#pragma once

#include <expected>

#include "dsp/adau_registers.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/toslink_pin_port.hpp"

namespace dsp::mixer {

/// TX_PWR, bit 2 of POWER_ENABLE1, on the chip. The other bits of the
/// register are read and written back as they are. For the composition to
/// hand to ToslinkPower: a host test fails the build if anything else names
/// it.
// uses-cert: stamp GOLD B4F1-AC78-8B5A-C2AF
class ToslinkPinRegister final : public IToslinkPinRegister {
public:
    /// Uses the registers, which must outlive this object.
    // uses-cert: stamp GOLD 602F-87D1-2386-53A3
    explicit ToslinkPinRegister(AdauRegisters& registers) noexcept
        : registers_(registers) {}

    /// A word with a bit the register does not have, as a silent chip
    /// gives, is Unhealthy.
    [[nodiscard]] std::expected<OutputPower, DspError> read() override;

    /// Reads the register and writes it back with TX_PWR alone changed; a
    /// word that cannot be real is Unhealthy and nothing is written.
    [[nodiscard]] std::expected<void, DspError> write(
        OutputPower power) override;

private:
    AdauRegisters& registers_;
};

}  // namespace dsp::mixer
