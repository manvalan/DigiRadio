// uses-cert: stamp-file GOLD 3887-0FEB-3202-D29C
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
#include "svc/little_endian.hpp"
#include "svc/playback_constants.hpp"
#include "svc/tune_target_codec.hpp"

namespace svc {

namespace {

/// The stored bytes of the last station.
// uses-cert: stamp GOLD 321D-38C8-471F-4AB8
std::span<const std::uint8_t> targetBytes(std::span<const std::uint8_t> bytes)
{
    return bytes.subspan(kPlaybackTargetOffset, kTuneTargetBytes);
}

/// The last station of the bytes, none, or Corrupt when no station could
/// have it.
// uses-cert: stamp GOLD E297-373A-E6E8-689A
std::expected<std::optional<TuneTarget>, PlaybackError> stationAt(
    std::span<const std::uint8_t> bytes)
{
    if (bytes[kPlaybackHasStationOffset] == 0) {
        return std::nullopt;
    }
    const auto target = TuneTargetCodec::read(targetBytes(bytes));
    if (!target) {
        return std::unexpected(PlaybackError::Corrupt);
    }
    return *target;
}

/// Checks the CRC-32 stored after the fields.
// uses-cert: stamp GOLD EA5F-715E-2440-5487
std::expected<void, PlaybackError> checkChecksum(
    std::span<const std::uint8_t> bytes)
{
    const std::uint32_t stored =
        readWord(bytes.subspan(kPlaybackChecksumOffset));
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

/// True when the flags, the band and the source are values that encode
/// writes.
// uses-cert: stamp GOLD 91F2-2D79-7427-0EEA
bool hasKnownFields(std::span<const std::uint8_t> bytes)
{
    return bytes[kPlaybackHasStationOffset] <= 1 &&
           TuneTargetCodec::hasKnownFields(targetBytes(bytes)) &&
           bytes[kPlaybackSourceOffset] <=
               static_cast<std::uint8_t>(AudioSource::Esp32);
}

}  // namespace

// uses-cert: stamp GOLD 77F3-6706-5DE9-CE0A
std::vector<std::uint8_t> PlaybackCodec::encode(const PlaybackState& state)
{
    const auto station = state.lastStation();
    std::vector<std::uint8_t> bytes{
        kPlaybackFormatVersion,
        static_cast<std::uint8_t>(station.has_value())};
    TuneTargetCodec::append(bytes, station.value_or(TuneTarget{}));
    bytes.push_back(static_cast<std::uint8_t>(state.volumeDb()));
    bytes.push_back(static_cast<std::uint8_t>(state.source()));
    appendWord(bytes, ble_maint::crc32(bytes));
    return bytes;
}

// uses-cert: stamp GOLD EC34-785D-333B-9581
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
    const auto station = stationAt(bytes);
    if (!station) {
        return std::unexpected(station.error());
    }
    return PlaybackState::create(
        *station,
        static_cast<std::int8_t>(bytes[kPlaybackVolumeOffset]),
        static_cast<AudioSource>(bytes[kPlaybackSourceOffset]));
}

}  // namespace svc
