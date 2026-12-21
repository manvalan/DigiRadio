// uses-cert: stamp-file GOLD 5B56-3DCF-116C-6B3D
/// @file
/// Byte layout of the stored playback state.

#include "svc/playback_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

#include "ble_maint/crc32.hpp"
#include "svc/playback_constants.hpp"

namespace svc {

namespace {

/// Appends the value as little-endian bytes.
// uses-cert: stamp GOLD A803-A9ED-3550-364F
void appendChecksum(std::vector<std::uint8_t>& out, std::uint32_t value)
{
    for (std::size_t index = 0; index < kPlaybackChecksumBytes; ++index) {
        out.push_back(
            static_cast<std::uint8_t>(value >> (index * kPlaybackByteBits)));
    }
}

}  // namespace

// uses-cert: stamp GOLD 6C76-3829-E855-9572
std::vector<std::uint8_t> PlaybackCodec::encode(const PlaybackState& state)
{
    std::vector<std::uint8_t> bytes{
        kPlaybackFormatVersion,
        static_cast<std::uint8_t>(state.lastStation().has_value()),
        state.lastStation().value_or(0),
        static_cast<std::uint8_t>(state.volumeDb()),
        static_cast<std::uint8_t>(state.source())};
    appendChecksum(bytes, ble_maint::crc32(bytes));
    return bytes;
}

}  // namespace svc
