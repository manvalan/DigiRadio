// uses-cert: stamp-file GOLD 1E6D-D97E-36BE-033D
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

// uses-cert: stamp GOLD FE66-E473-68A0-7125
void Crc32Accumulator::update(std::span<const std::uint8_t> bytes) noexcept
{
    for (const std::uint8_t byte : bytes) {
        register_ = absorbByte(register_, byte);
    }
}

// uses-cert: stamp GOLD 59E9-2E56-A67D-293D
core::Crc32 Crc32Accumulator::value() const noexcept
{
    return core::Crc32{register_ ^ kImageCrcXorOut};
}

}  // namespace radio
