// uses-cert: stamp-file GOLD DDB3-75AE-AE3C-D265
/// @file
/// Big-endian numbers inside byte sequences.

#include "dsp/big_endian.hpp"

#include <ranges>

#include "dsp/dsp_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 4188-E25E-B4A4-8946
std::uint32_t readBigEndian(std::span<const std::uint8_t> field)
{
    std::uint32_t value = 0;
    for (const std::uint8_t byte : field) {
        value = (value << kByteBits) | byte;
    }
    return value;
}

// uses-cert: stamp GOLD B732-5239-62BE-EFC4
void writeBigEndian(std::span<std::uint8_t> field, std::uint32_t value)
{
    for (std::uint8_t& byte : std::views::reverse(field)) {
        byte = static_cast<std::uint8_t>(value & kByteMask);
        value >>= kByteBits;
    }
}

}  // namespace dsp
