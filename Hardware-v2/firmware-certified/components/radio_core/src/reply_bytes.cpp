// uses-cert: stamp-file GOLD 4B99-0A49-B82A-F2CD
/// @file
/// Little-endian numbers of a reply.

#include "reply_bytes.hpp"

#include "radio/radio_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 8034-4533-7D2C-C606
std::uint16_t readLe16(std::span<const std::uint8_t> bytes,
                       std::size_t offset) noexcept
{
    return static_cast<std::uint16_t>(
        bytes[offset] | (bytes[offset + 1] << kBitsPerByte));
}

// uses-cert: stamp GOLD E1CC-DA34-7F0B-8D1D
std::uint32_t readLe32(std::span<const std::uint8_t> bytes,
                       std::size_t offset) noexcept
{
    const std::uint32_t high = readLe16(bytes, offset + sizeof(std::uint16_t));
    return readLe16(bytes, offset) | (high << kBitsPerHalf);
}

}  // namespace radio
