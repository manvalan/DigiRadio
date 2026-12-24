// uses-cert: stamp-file GOLD D8E9-588B-392C-6B85
/// @file
/// Chip bus that transfers only with the analog supply on.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "dsp/adau_bus.hpp"
#include "dsp/analog_power.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// Asks the supply before every transfer, so that a supply lost in the
/// middle of a download ends it: the lines of an unpowered chip are not
/// driven. A transfer already under way is not stopped.
// uses-cert: stamp GOLD C23D-51F3-AAD0-F6D4
class GatedAdauBus final : public IAdauBus {
public:
    /// Both must outlive the object.
    // uses-cert: stamp GOLD FF77-858E-E8DD-D563
    GatedAdauBus(IAdauBus& inner, const IAnalogPower& power) noexcept
        : inner_(inner), power_(power) {}

    /// Forwards the write, or NotPowered without touching the bus.
    std::expected<void, DspError> write(
        std::uint16_t address, std::span<const std::uint8_t> data) override;

    /// Forwards the read, or NotPowered without touching the bus.
    std::expected<void, DspError> read(
        std::uint16_t address, std::span<std::uint8_t> out) override;

private:
    IAdauBus& inner_;
    const IAnalogPower& power_;
};

}  // namespace dsp
