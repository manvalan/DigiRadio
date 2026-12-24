// uses-cert: stamp-file GOLD 19B6-EBDA-ACAA-0F33
/// @file
/// Header of a transfer on the ADAU1452 SPI slave port.

#include "dsp/spi_frame.hpp"

namespace dsp {

namespace {

/// First header byte: chip address shifted over the R/W bit.
// uses-cert: stamp GOLD 3949-9835-D477-1955
std::uint8_t firstByte(SpiOp op)
{
    const std::uint8_t rw = op == SpiOp::Read ? kReadBit : 0;
    return static_cast<std::uint8_t>((kChipAddress << 1) | rw);
}

}  // namespace

// uses-cert: stamp GOLD 2878-27CC-4A71-F7D9
SpiHeader spiHeader(SpiOp op, std::uint16_t address)
{
    return SpiHeader{
        firstByte(op),
        static_cast<std::uint8_t>(address >> kByteBits),
        static_cast<std::uint8_t>(address & kByteMask),
    };
}

}  // namespace dsp
