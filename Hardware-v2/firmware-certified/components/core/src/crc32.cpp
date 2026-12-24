// uses-cert: stamp-file GOLD 4690-9E6E-BE48-141E
/// @file
/// CRC-32 implementation: one register, updated bit by bit.
#include "core/crc32.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#include "core/constants.hpp"

namespace core {

namespace {

/// Moves the register by one bit, folding in the polynomial when a 1 falls out.
// uses-cert: stamp GOLD D1DE-8F34-27EF-4002
std::uint32_t shiftBit(std::uint32_t crc)
{
    const std::uint32_t shifted = crc >> 1;
    if ((crc & 1) != 0) {
        return shifted ^ kCrcPolynomial;
    }
    return shifted;
}

/// Folds one byte into the register, one bit at a time.
// uses-cert: stamp GOLD A29D-6187-9AA7-BBF4
std::uint32_t absorbByte(std::uint32_t crc, std::uint8_t byte)
{
    std::uint32_t result = crc ^ byte;
    for (std::size_t bit = 0; bit < kByteBits; ++bit) {
        result = shiftBit(result);
    }
    return result;
}

}  // namespace

// uses-cert: stamp GOLD 4147-CBD1-C243-9DCA
std::uint32_t crc32(std::span<const std::uint8_t> bytes)
{
    std::uint32_t crc = kCrcInitial;
    for (const std::uint8_t byte : bytes) {
        crc = absorbByte(crc, byte);
    }
    return crc ^ kCrcXorOut;
}

}  // namespace core
