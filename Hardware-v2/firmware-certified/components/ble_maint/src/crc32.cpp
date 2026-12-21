// uses-cert: stamp-file GOLD BB57-F8C0-1EEE-26AE
/// @file
/// CRC-32 implementation: one register, updated bit by bit.
#include "ble_maint/crc32.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

namespace {

/// Moves the register by one bit, folding in the polynomial when a 1 falls out.
// uses-cert: stamp GOLD A4B2-45A4-427F-E0C9
std::uint32_t shiftBit(std::uint32_t crc)
{
    const std::uint32_t shifted = crc >> 1;
    if ((crc & 1) != 0) {
        return shifted ^ kCrcPolynomial;
    }
    return shifted;
}

/// Folds one byte into the register, one bit at a time.
// uses-cert: stamp GOLD B9E5-4A33-BC65-B69F
std::uint32_t absorbByte(std::uint32_t crc, std::uint8_t byte)
{
    std::uint32_t result = crc ^ byte;
    for (std::size_t bit = 0; bit < kByteBits; ++bit) {
        result = shiftBit(result);
    }
    return result;
}

}  // namespace

// uses-cert: stamp GOLD 370D-FF3F-4F82-F61E
std::uint32_t crc32(std::span<const std::uint8_t> bytes)
{
    std::uint32_t crc = kCrcInitial;
    for (const std::uint8_t byte : bytes) {
        crc = absorbByte(crc, byte);
    }
    return crc ^ kCrcXorOut;
}

}  // namespace ble_maint
