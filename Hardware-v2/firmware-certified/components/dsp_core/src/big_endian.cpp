// uses-cert: stamp-file GOLD 53F6-A19D-916F-A2DA
/// @file
/// Big-endian numbers inside byte sequences.

#include "dsp/big_endian.hpp"

#include <ranges>

#include "dsp/dsp_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD CC7E-4443-E9E9-E121
std::uint32_t readBigEndian(std::span<const std::uint8_t> field)
{
    std::uint32_t value = 0;
    for (const std::uint8_t byte : field) {
        value = (value << kByteBits) | byte;
    }
    return value;
}

// uses-cert: stamp GOLD 2DE1-4D78-986C-9943
void writeBigEndian(std::span<std::uint8_t> field, std::uint32_t value)
{
    for (std::uint8_t& byte : std::views::reverse(field)) {
        byte = static_cast<std::uint8_t>(value & kByteMask);
        value >>= kByteBits;
    }
}

}  // namespace dsp
