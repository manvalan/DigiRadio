// uses-cert: stamp-file GOLD EADA-4ADA-8F14-8C34
/// @file
/// The transmitter enable of the optical output over the ADAU registers.
#pragma once

#include <expected>

#include "dsp/adau_registers.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/toslink_register_port.hpp"

namespace dsp::mixer {

/// SPDIF_TX_EN on the chip. For the composition to hand to ToslinkPower: a
/// host test fails the build if anything else names it.
// uses-cert: stamp GOLD D41A-09CE-5D6C-ECC9
class ToslinkEnableRegister final : public IToslinkEnableRegister {
public:
    /// Uses the registers, which must outlive this object.
    // uses-cert: stamp GOLD 5DF1-E268-BAEB-EBB8
    explicit ToslinkEnableRegister(AdauRegisters& registers) noexcept
        : registers_(registers) {}

    /// A word with a reserved bit, as a silent chip gives, is Unhealthy.
    [[nodiscard]] std::expected<OutputPower, DspError> read() override;

    /// Writes TXEN.
    [[nodiscard]] std::expected<void, DspError> write(
        OutputPower power) override;

private:
    AdauRegisters& registers_;
};

}  // namespace dsp::mixer
