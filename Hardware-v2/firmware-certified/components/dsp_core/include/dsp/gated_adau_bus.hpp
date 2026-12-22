// uses-cert: stamp-file GOLD 8871-A5C5-4FB9-3D62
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
// uses-cert: stamp GOLD D21E-EE2C-2BA0-7243
class GatedAdauBus final : public IAdauBus {
public:
    /// Both must outlive the object.
    // uses-cert: stamp GOLD B258-2AF4-806B-88C5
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
