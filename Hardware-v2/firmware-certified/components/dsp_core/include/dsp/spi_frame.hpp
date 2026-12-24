// uses-cert: stamp-file GOLD 2CFE-C10C-7908-5C24
/// @file
/// Header of a transfer on the ADAU1452 SPI slave port.
#pragma once

#include <array>
#include <cstdint>

#include "dsp/dsp_constants.hpp"

namespace dsp {

/// Direction of a transfer.
enum class SpiOp : std::uint8_t { Write, Read };

/// The bytes that open a transfer: chip address with R/W bit, then the
/// 16-bit register or memory address, high byte first.
using SpiHeader = std::array<std::uint8_t, kHeaderBytes>;

/// Builds the header of a transfer. Pure: it touches no bus.
[[nodiscard]] SpiHeader spiHeader(SpiOp op, std::uint16_t address);

}  // namespace dsp
