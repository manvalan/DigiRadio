// uses-cert: stamp-file GOLD E39A-456E-A2D1-A6F8
/// @file
/// Little-endian numbers of a reply.

#include "reply_bytes.hpp"

#include "radio/radio_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 08D0-B81A-02D9-F620
std::uint16_t readLe16(std::span<const std::uint8_t> bytes,
                       std::size_t offset) noexcept
{
    return static_cast<std::uint16_t>(
        bytes[offset] | (bytes[offset + 1] << kBitsPerByte));
}

// uses-cert: stamp GOLD 002D-DA56-734B-DB5F
std::uint32_t readLe32(std::span<const std::uint8_t> bytes,
                       std::size_t offset) noexcept
{
    const std::uint32_t high = readLe16(bytes, offset + sizeof(std::uint16_t));
    return readLe16(bytes, offset) | (high << kBitsPerHalf);
}

}  // namespace radio
