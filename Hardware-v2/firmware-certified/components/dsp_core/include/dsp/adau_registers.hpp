// uses-cert: stamp-file GOLD 7FFD-3596-9874-DB31
/// @file
/// 16-bit register access on the ADAU1452.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/healthy_read.hpp"

namespace dsp {

/// Register access over the bus, high byte first.
// uses-cert: stamp GOLD 833E-BEB2-A4AA-0226
class AdauRegisters {
public:
    /// Uses the bus, which must outlive this object.
    // uses-cert: stamp GOLD 392B-5E2E-87EE-8463
    explicit AdauRegisters(IAdauBus& bus) noexcept : bus_(bus) {}

    /// Writes one register.
    std::expected<void, DspError> write16(
        std::uint16_t address, std::uint16_t value);

    /// Reads one register. The value is raw: a silent chip reads 0x0000 or
    /// 0xFFFF, and the checks of healthy_read.hpp decide what it proves.
    [[nodiscard]] RegisterRead read16(std::uint16_t address) const;

private:
    IAdauBus& bus_;
};

}  // namespace dsp
