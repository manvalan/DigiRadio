// uses-cert: stamp-file GOLD 6A43-8806-103B-7418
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
// uses-cert: stamp GOLD 2E87-8955-F24E-1D25
std::expected<std::optional<TuneTarget>, PlaybackDecodeError> stationAt(
    std::span<const std::uint8_t> bytes)
{
    if (bytes[kPlaybackHasStationOffset] == 0) {
        return std::nullopt;
    }
    const auto target = TuneTargetCodec::read(targetBytes(bytes));
    if (!target) {
        return std::unexpected(PlaybackDecodeError::Corrupt);
    }
    return *target;
}

/// Checks the CRC-32 stored after the fields.
// uses-cert: stamp GOLD 7E9D-BC8C-DF88-A663
std::expected<void, PlaybackDecodeError> checkChecksum(
    std::span<const std::uint8_t> bytes)
{
    const std::uint32_t stored =
        readWord(bytes.subspan(kPlaybackChecksumOffset));
    if (ble_maint::crc32(bytes.first(kPlaybackChecksumOffset)) != stored) {
        return std::unexpected(PlaybackDecodeError::Corrupt);
    }
    return {};
}

/// Checks that there is something, of a known version and of the right size.
// uses-cert: stamp GOLD 67A6-62E4-63A5-37CF
std::expected<void, PlaybackDecodeError> checkFrame(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.empty()) {
        return std::unexpected(PlaybackDecodeError::Corrupt);
    }
    if (bytes[kPlaybackVersionOffset] != kPlaybackFormatVersion) {
        return std::unexpected(PlaybackDecodeError::UnknownVersion);
    }
    if (bytes.size() != kPlaybackStoredBytes) {
        return std::unexpected(PlaybackDecodeError::Corrupt);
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

// uses-cert: stamp GOLD CBEA-AD74-EB4C-4C30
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

// uses-cert: stamp GOLD 42B0-D0E8-93D9-598D
std::expected<PlaybackState, PlaybackDecodeError> PlaybackCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    const std::expected<void, PlaybackDecodeError> frame = checkFrame(bytes);
    if (!frame) {
        return std::unexpected(frame.error());
    }
    if (!hasKnownFields(bytes)) {
        return std::unexpected(PlaybackDecodeError::Corrupt);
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
