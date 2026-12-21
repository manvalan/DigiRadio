// uses-cert: stamp-file GOLD C7D7-5D9D-4C2C-CD0F
/// @file
/// Bitwise CRC-32/IEEE, without a table.
#include "storage/crc32.hpp"

namespace storage {
namespace {

/// Register after one more byte has been shifted through it.
// uses-cert: stamp GOLD 47A0-A7E9-8DA7-DC8A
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

// uses-cert: stamp GOLD FA2D-B8C6-ED74-1015
void Crc32::update(std::span<const std::uint8_t> data) noexcept
{
    for (const std::uint8_t byte : data) {
        register_ = shiftByte(register_, byte);
    }
}

// uses-cert: stamp GOLD 0047-8BBD-A349-D827
std::uint32_t Crc32::value() const noexcept
{
    return register_ ^ kCrc32FinalXor;
}

}  // namespace storage
