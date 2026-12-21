// uses-cert: stamp-file GOLD E3C4-0E16-0404-EE61
/// @file
/// Header of a transfer on the ADAU1452 SPI slave port.

#include "dsp/spi_frame.hpp"

namespace dsp {

namespace {

/// First header byte: chip address shifted over the R/W bit.
// uses-cert: stamp GOLD 98D4-BED6-79A5-5EA4
std::uint8_t firstByte(SpiOp op)
{
    const std::uint8_t rw = op == SpiOp::Read ? kReadBit : 0;
    return static_cast<std::uint8_t>((kChipAddress << 1) | rw);
}

}  // namespace

// uses-cert: stamp GOLD 1891-DD11-C9E0-3D9D
SpiHeader spiHeader(SpiOp op, std::uint16_t address)
{
    return SpiHeader{
        firstByte(op),
        static_cast<std::uint8_t>(address >> kByteBits),
        static_cast<std::uint8_t>(address & kByteMask),
    };
}

}  // namespace dsp
