// uses-cert: stamp-file GOLD E045-C154-695A-6844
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
// uses-cert: stamp GOLD 5E0F-5199-AC65-E14F
class AdauRegisters {
public:
    /// Uses the bus, which must outlive this object.
    // uses-cert: stamp GOLD ABCD-1CD2-EFCB-CBEC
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
