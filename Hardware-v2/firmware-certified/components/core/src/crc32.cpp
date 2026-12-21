// uses-cert: stamp-file GOLD 1718-B7C1-59AE-8E11
/// @file
/// CRC-32 implementation: one register, updated bit by bit.
#include "core/crc32.hpp"

#include "core/crc_constants.hpp"

namespace core {

namespace {

/// Moves the register by one bit; a 1 falling out folds the polynomial in.
// uses-cert: stamp GOLD 72B7-7ACF-4689-B0C4
std::uint32_t shiftBit(std::uint32_t crc) noexcept
{
    const std::uint32_t shifted = crc >> 1;
    if ((crc & 1) != 0) {
        return shifted ^ kCrc32Polynomial;
    }
    return shifted;
}

/// Folds one byte into the register.
// uses-cert: stamp GOLD B3E1-1A48-1C1F-F41D
std::uint32_t absorbByte(std::uint32_t crc, std::uint8_t byte) noexcept
{
    std::uint32_t result = crc ^ byte;
    for (std::uint8_t bit = 0; bit < kCrc32BitsPerByte; ++bit) {
        result = shiftBit(result);
    }
    return result;
}

}  // namespace

// uses-cert: stamp GOLD 62E7-5D7B-53EE-8546
Crc32 crc32(std::span<const std::uint8_t> bytes) noexcept
{
    std::uint32_t crc = kCrc32Initial;
    for (const std::uint8_t byte : bytes) {
        crc = absorbByte(crc, byte);
    }
    return Crc32{crc ^ kCrc32XorOut};
}

}  // namespace core
