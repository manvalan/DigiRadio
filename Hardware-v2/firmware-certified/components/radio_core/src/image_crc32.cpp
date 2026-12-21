// uses-cert: stamp-file GOLD E2FE-9895-40BB-65D2
/// @file
/// CRC-32: one register, updated bit by bit.

#include "radio/image_crc32.hpp"

#include <cstddef>

#include "radio/radio_constants.hpp"

namespace radio {

namespace {

/// Folds one byte into the register, one bit at a time.
// uses-cert: stamp GOLD 0F75-A1D2-8A99-D4EF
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

// uses-cert: stamp GOLD 5A04-9631-3B9F-73E5
void Crc32::update(std::span<const std::uint8_t> bytes) noexcept
{
    for (const std::uint8_t byte : bytes) {
        register_ = absorbByte(register_, byte);
    }
}

// uses-cert: stamp GOLD 53BA-F5E7-E8A6-F8E4
std::uint32_t Crc32::value() const noexcept
{
    return register_ ^ kImageCrcXorOut;
}

}  // namespace radio
