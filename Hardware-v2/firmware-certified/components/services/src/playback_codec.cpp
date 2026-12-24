// uses-cert: stamp-file GOLD AA88-D49F-A988-338F
/// @file
/// Byte layout of the stored playback state.

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "svc/playback_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "svc/playback_constants.hpp"
#include "svc/stored_volume.hpp"
#include "svc/tune_target_codec.hpp"

namespace svc {

namespace {

/// The stored bytes of the last station.
// uses-cert: stamp GOLD D069-C7C7-B12F-A2EC
std::span<const std::uint8_t> targetBytes(std::span<const std::uint8_t> bytes)
{
    return bytes.subspan(kPlaybackTargetOffset, kTuneTargetBytes);
}

/// The last station of the bytes, none, or Corrupt when no station could
/// have it.
// uses-cert: stamp GOLD 03D3-C602-0B50-1847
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
// uses-cert: stamp GOLD E166-D222-A555-F996
std::expected<void, PlaybackDecodeError> checkChecksum(
    std::span<const std::uint8_t> bytes)
{
    const std::size_t body = bytes.size() - kPlaybackChecksumBytes;
    if (core::crc32(bytes.first(body)) != core::readU32Le(bytes, body)) {
        return std::unexpected(PlaybackDecodeError::Corrupt);
    }
    return {};
}

/// Bytes of a stored state of that version, or nothing for an unknown one.
// uses-cert: stamp GOLD 68DB-6C5E-584F-A3F1
std::optional<std::size_t> storedBytesOf(std::uint8_t version)
{
    if (version == kPlaybackFormatVersion) {
        return kPlaybackStoredBytes;
    }
    if (version == kPlaybackSecondFormatVersion) {
        return kPlaybackSecondStoredBytes;
    }
    return std::nullopt;
}

/// Checks that there is something, of a known version and of the right size.
// uses-cert: stamp GOLD C2A6-B0BC-4349-9E14
std::expected<void, PlaybackDecodeError> checkFrame(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.empty()) {
        return std::unexpected(PlaybackDecodeError::Corrupt);
    }
    const auto size = storedBytesOf(bytes[kPlaybackVersionOffset]);
    if (!size) {
        return std::unexpected(PlaybackDecodeError::UnknownVersion);
    }
    if (bytes.size() != *size) {
        return std::unexpected(PlaybackDecodeError::Corrupt);
    }
    return checkChecksum(bytes);
}

/// True when the flags, the band and the source are values that encode
/// writes.
// uses-cert: stamp GOLD B025-37B8-72B3-0042
bool hasKnownFields(std::span<const std::uint8_t> bytes)
{
    return bytes[kPlaybackHasStationOffset] <= 1 &&
           TuneTargetCodec::hasKnownFields(targetBytes(bytes)) &&
           bytes[kPlaybackSourceOffset] <=
               static_cast<std::uint8_t>(AudioSource::Esp32);
}

/// The state of the fields of a checked frame, in the current layout.
// uses-cert: stamp GOLD DE3F-3045-5A36-634B
std::expected<PlaybackState, PlaybackDecodeError> readFields(
    std::span<const std::uint8_t> bytes)
{
    if (!hasKnownFields(bytes)) {
        return std::unexpected(PlaybackDecodeError::Corrupt);
    }
    const auto station = stationAt(bytes);
    if (!station) {
        return std::unexpected(station.error());
    }
    const auto volume = readVolume(bytes, kPlaybackVolumeOffset);
    if (!volume) {
        return std::unexpected(PlaybackDecodeError::OutOfRange);
    }
    return PlaybackState::create(
        *station, *volume,
        static_cast<AudioSource>(bytes[kPlaybackSourceOffset]));
}

}  // namespace

// uses-cert: stamp GOLD 8F6F-B89C-07BB-D04B
std::vector<std::uint8_t> PlaybackCodec::encode(const PlaybackState& state)
{
    const auto station = state.lastStation();
    std::vector<std::uint8_t> bytes{
        kPlaybackFormatVersion,
        static_cast<std::uint8_t>(station.has_value())};
    if (station) {
        TuneTargetCodec::append(bytes, *station);
    } else {
        TuneTargetCodec::appendAbsent(bytes);
    }
    appendVolume(bytes, state.volume());
    bytes.push_back(static_cast<std::uint8_t>(state.source()));
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

// uses-cert: stamp GOLD 1AC8-AF72-AF10-E96C
std::expected<PlaybackState, PlaybackDecodeError> PlaybackCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    const std::expected<void, PlaybackDecodeError> frame = checkFrame(bytes);
    if (!frame) {
        return std::unexpected(frame.error());
    }
    if (bytes[kPlaybackVersionOffset] == kPlaybackSecondFormatVersion) {
        return readFields(withWideVolume(bytes, kPlaybackVolumeOffset));
    }
    return readFields(bytes);
}

}  // namespace svc
