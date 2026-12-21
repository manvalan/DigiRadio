// uses-cert: stamp-file GOLD 9DD6-D315-ADF3-8285
/// @file
/// Byte layout of the stored playback state.

#include "svc/playback_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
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

/// The station of the bytes, if the flag says there is one.
// uses-cert: stamp GOLD CD0C-25A1-207B-F427
std::optional<std::uint8_t> stationAt(std::span<const std::uint8_t> bytes)
{
    if (bytes[kPlaybackHasStationOffset] == 0) {
        return std::nullopt;
    }
    return bytes[kPlaybackStationOffset];
}

/// Checks that there is something, of a known version and of the right size.
// uses-cert: stamp GOLD E742-4AFD-C500-97A5
std::expected<void, PlaybackError> checkFrame(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.empty()) {
        return std::unexpected(PlaybackError::Corrupt);
    }
    if (bytes[kPlaybackVersionOffset] != kPlaybackFormatVersion) {
        return std::unexpected(PlaybackError::UnknownVersion);
    }
    if (bytes.size() != kPlaybackStoredBytes) {
        return std::unexpected(PlaybackError::Corrupt);
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD 797A-3D9F-BDE0-188F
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

// uses-cert: stamp GOLD 712C-1B84-BEB8-F6D1
std::expected<PlaybackState, PlaybackError> PlaybackCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    const std::expected<void, PlaybackError> frame = checkFrame(bytes);
    if (!frame) {
        return std::unexpected(frame.error());
    }
    return PlaybackState::create(
        stationAt(bytes),
        static_cast<std::int8_t>(bytes[kPlaybackVolumeOffset]),
        static_cast<AudioSource>(bytes[kPlaybackSourceOffset]));
}

}  // namespace svc
