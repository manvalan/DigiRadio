// uses-cert: stamp-file GOLD 6FEA-A85F-B400-0F67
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

/// The volume of the signed byte, or OutOfRange.
// uses-cert: stamp GOLD FBE2-F67A-B7B9-D180
std::expected<core::VolumeLevel, PlaybackDecodeError> volumeAt(
    std::span<const std::uint8_t> bytes)
{
    const core::Level<core::dB> stored{
        static_cast<std::int8_t>(bytes[kPlaybackVolumeOffset])};
    const auto volume =
        core::VolumeLevel::make(core::convertTo<core::ddB>(stored));
    if (!volume) {
        return std::unexpected(PlaybackDecodeError::OutOfRange);
    }
    return *volume;
}

/// Checks the CRC-32 stored after the fields.
// uses-cert: stamp GOLD BA1D-C2E2-EDA1-0C7C
std::expected<void, PlaybackDecodeError> checkChecksum(
    std::span<const std::uint8_t> bytes)
{
    const std::uint32_t stored =
        core::readU32Le(bytes, kPlaybackChecksumOffset);
    if (core::crc32(bytes.first(kPlaybackChecksumOffset)) != stored) {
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

// uses-cert: stamp GOLD 26B3-11CF-EF5A-22B1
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
    const auto whole = core::truncateTo<core::dB>(state.volume().value());
    bytes.push_back(static_cast<std::uint8_t>(whole.value()));
    bytes.push_back(static_cast<std::uint8_t>(state.source()));
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

// uses-cert: stamp GOLD 782B-97C2-5A5F-7A14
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
    const auto volume = volumeAt(bytes);
    if (!volume) {
        return std::unexpected(volume.error());
    }
    return PlaybackState::create(
        *station, *volume,
        static_cast<AudioSource>(bytes[kPlaybackSourceOffset]));
}

}  // namespace svc
