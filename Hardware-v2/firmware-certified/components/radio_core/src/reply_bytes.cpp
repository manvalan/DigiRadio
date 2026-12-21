// uses-cert: stamp-file GOLD 236B-03F0-ED5D-B643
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

}  // namespace radio
