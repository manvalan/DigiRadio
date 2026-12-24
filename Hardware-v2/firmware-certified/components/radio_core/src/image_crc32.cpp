// uses-cert: stamp-file GOLD E1F5-895B-A25F-7448
/// @file
/// CRC-32: one register, updated bit by bit.

#include "radio/image_crc32.hpp"

#include <cstddef>

#include "radio/radio_constants.hpp"

namespace radio {

namespace {

/// Folds one byte into the register, one bit at a time.
// uses-cert: stamp GOLD CC5D-8724-1044-0492
std::uint32_t absorbByte(std::uint32_t state, std::uint8_t byte) noexcept
{
    state ^= byte;
    for (std::size_t bit = 0; bit < kBitsPerByte; ++bit) {
        const bool fold = (state & 1) != 0;
        state >>= 1;
        state ^= fold ? kImageCrcPolynomial : 0;
    }
    return state;
}

}  // namespace

// uses-cert: stamp GOLD D3A3-D88E-1AB7-AC88
void Crc32Accumulator::update(std::span<const std::uint8_t> bytes) noexcept
{
    for (const std::uint8_t byte : bytes) {
        register_ = absorbByte(register_, byte);
    }
}

// uses-cert: stamp GOLD D388-1538-F5A5-EFC6
core::Crc32 Crc32Accumulator::value() const noexcept
{
    return core::Crc32{register_ ^ kImageCrcXorOut};
}

}  // namespace radio
