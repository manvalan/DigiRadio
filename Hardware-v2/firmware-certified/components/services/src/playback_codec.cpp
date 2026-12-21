// uses-cert: stamp-file GOLD 48D0-5D1D-A89A-7995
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

/// The little-endian number held by the bytes.
// uses-cert: stamp GOLD B387-264F-7EE4-7FA8
std::uint32_t readLittleEndian(std::span<const std::uint8_t> bytes)
{
    std::uint32_t value = 0;
    for (std::size_t index = 0; index < bytes.size(); ++index) {
        value |= static_cast<std::uint32_t>(bytes[index])
                 << (index * kPlaybackByteBits);
    }
    return value;
}

/// Checks the CRC-32 stored after the fields.
// uses-cert: stamp GOLD 8A33-88D7-55C4-E74C
std::expected<void, PlaybackError> checkChecksum(
    std::span<const std::uint8_t> bytes)
{
    const std::uint32_t stored =
        readLittleEndian(bytes.subspan(kPlaybackChecksumOffset));
    if (ble_maint::crc32(bytes.first(kPlaybackChecksumOffset)) != stored) {
        return std::unexpected(PlaybackError::Corrupt);
    }
    return {};
}

/// Checks that there is something, of a known version and of the right size.
// uses-cert: stamp GOLD 5D42-6072-5FE5-BC21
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
    return checkChecksum(bytes);
}

/// True when the flag and the source are values that encode writes.
// uses-cert: stamp GOLD B2F6-4071-0F57-7AE9
bool hasKnownFields(std::span<const std::uint8_t> bytes)
{
    return bytes[kPlaybackHasStationOffset] <= 1 &&
           bytes[kPlaybackSourceOffset] <=
               static_cast<std::uint8_t>(AudioSource::Esp32);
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

// uses-cert: stamp GOLD 3292-5888-9B81-33F3
std::expected<PlaybackState, PlaybackError> PlaybackCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    const std::expected<void, PlaybackError> frame = checkFrame(bytes);
    if (!frame) {
        return std::unexpected(frame.error());
    }
    if (!hasKnownFields(bytes)) {
        return std::unexpected(PlaybackError::Corrupt);
    }
    return PlaybackState::create(
        stationAt(bytes),
        static_cast<std::int8_t>(bytes[kPlaybackVolumeOffset]),
        static_cast<AudioSource>(bytes[kPlaybackSourceOffset]));
}

}  // namespace svc
