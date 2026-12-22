// uses-cert: stamp-file GOLD E661-AFB4-FC29-D7B5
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
// uses-cert: stamp GOLD B5A3-90F0-9403-D28A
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
// uses-cert: stamp GOLD C5F8-E9CE-89AD-6603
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
// uses-cert: stamp GOLD 98ED-3BFF-8DA5-CADC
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
// uses-cert: stamp GOLD 91F2-2D79-7427-0EEA
bool hasKnownFields(std::span<const std::uint8_t> bytes)
{
    return bytes[kPlaybackHasStationOffset] <= 1 &&
           TuneTargetCodec::hasKnownFields(targetBytes(bytes)) &&
           bytes[kPlaybackSourceOffset] <=
               static_cast<std::uint8_t>(AudioSource::Esp32);
}

/// The state of the fields of a checked frame, in the current layout.
// uses-cert: stamp GOLD 787B-0515-3C52-63B1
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

// uses-cert: stamp GOLD DB2E-CB67-A128-DBCE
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

// uses-cert: stamp GOLD 0578-E518-8D41-C5AA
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
