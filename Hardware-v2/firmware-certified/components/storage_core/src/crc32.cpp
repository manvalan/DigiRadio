// uses-cert: stamp-file GOLD 5E5A-7467-EECB-F806
/// @file
/// Bitwise CRC-32/IEEE, without a table.
#include "storage/crc32.hpp"

namespace storage {
namespace {

/// Register after one more byte has been shifted through it.
// uses-cert: stamp GOLD 70A5-040C-3E54-8438
std::uint32_t shiftByte(std::uint32_t state, std::uint8_t byte) noexcept
{
    state ^= byte;
    for (int bit = 0; bit < kCrc32BitsPerByte; ++bit) {
        const std::uint32_t feedback = (state & 1U) ? kCrc32Polynomial : 0U;
        state = (state >> 1U) ^ feedback;
    }
    return state;
}

}  // namespace

// uses-cert: stamp GOLD 5417-7DA3-DCD3-32B1
void Crc32::update(std::span<const std::uint8_t> data) noexcept
{
    for (const std::uint8_t byte : data) {
        register_ = shiftByte(register_, byte);
    }
}

// uses-cert: stamp GOLD 162F-1271-3442-A2E9
std::uint32_t Crc32::value() const noexcept
{
    return register_ ^ kCrc32FinalXor;
}

}  // namespace storage
