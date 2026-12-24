// uses-cert: stamp-file GOLD 6C70-7103-D9E9-DE1E
/// @file
/// Byte layout of the stored station list.

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "svc/station_blob_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string_view>
#include <variant>
#include <vector>

#include "svc/station_constants.hpp"
#include "svc/tune_target_codec.hpp"

namespace svc {

namespace {

/// Appends the preset key: flag and number.
// uses-cert: stamp GOLD 88D6-A23D-6CF6-578A
void appendSlot(std::vector<std::uint8_t>& out,
                std::optional<PresetSlot> slot)
{
    out.push_back(static_cast<std::uint8_t>(slot.has_value()));
    out.push_back(
        static_cast<std::uint8_t>(slot ? slot->number() : 0));
}

/// Appends the length of the name and the name, padded with zeros.
// uses-cert: stamp GOLD 8597-77FC-63FB-69C7
void appendName(std::vector<std::uint8_t>& out, std::string_view name)
{
    out.push_back(static_cast<std::uint8_t>(name.size()));
    out.insert(out.end(), name.begin(), name.end());
    out.insert(out.end(), kMaxStationNameBytes - name.size(), 0);
}

/// Appends the fixed-length record of the station.
// uses-cert: stamp GOLD 1570-D4BB-AB3B-BEBD
void appendRecord(std::vector<std::uint8_t>& out, const Station& station)
{
    TuneTargetCodec::append(out, station.tuneTarget());
    appendSlot(out, station.presetSlot());
    appendName(out, station.name());
}

/// Checks that the count is possible and the length is the one it implies.
// uses-cert: stamp GOLD 02B5-3B31-01DC-AF6C
std::expected<void, StationBlobError> checkLength(
    std::span<const std::uint8_t> bytes)
{
    constexpr std::size_t kEnvelope =
        kStationBlobHeaderBytes + kStationBlobWordBytes;
    if (bytes.size() < kEnvelope) {
        return std::unexpected(StationBlobError::Corrupt);
    }
    const std::size_t count = bytes[kStationBlobCountOffset];
    if (count > kMaxStations ||
        bytes.size() != kEnvelope + count * kStationRecordBytes) {
        return std::unexpected(StationBlobError::Corrupt);
    }
    return {};
}

/// Checks the version first, then the length and the CRC-32.
// uses-cert: stamp GOLD ACF6-8A83-5177-5A25
std::expected<void, StationBlobError> checkFrame(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.empty()) {
        return std::unexpected(StationBlobError::Corrupt);
    }
    if (bytes[kStationBlobVersionOffset] != kStationBlobVersion) {
        return std::unexpected(StationBlobError::UnknownVersion);
    }
    if (const auto length = checkLength(bytes); !length) {
        return length;
    }
    const std::size_t body = bytes.size() - kStationBlobWordBytes;
    if (core::crc32(bytes.first(body)) != core::readU32Le(bytes, body)) {
        return std::unexpected(StationBlobError::Corrupt);
    }
    return {};
}

/// The preset key of the record, none, or why its number is refused.
// uses-cert: stamp GOLD C6A5-BCE9-D29C-2E0E
std::expected<std::optional<PresetSlot>, StationError> slotAt(
    std::span<const std::uint8_t> record)
{
    if (record[kStationHasSlotOffset] == 0) {
        return std::nullopt;
    }
    return PresetSlot::make(record[kStationSlotOffset]);
}

/// The station of the record with that target.
// uses-cert: stamp GOLD B66C-B730-FB4F-BA8D
std::expected<Station, StationError> stationFor(
    const TuneTarget& target, const StationName& name,
    std::optional<PresetSlot> slot)
{
    if (const auto* dab = std::get_if<DabTarget>(&target)) {
        return Station::dab(*dab, name, slot);
    }
    return Station::fm(std::get<core::Frequency<core::kHz>>(target), name,
                       slot);
}

/// The station of the record, through the checks of the Station factories.
// uses-cert: stamp GOLD 4BB9-6FFD-7484-DC07
std::expected<Station, StationError> stationAt(
    std::span<const std::uint8_t> record)
{
    const auto name = StationName::make(
        {reinterpret_cast<const char*>(&record[kStationNameOffset]),
         record[kStationNameLengthOffset]});
    const auto slot = slotAt(record);
    if (!name || !slot) {
        return std::unexpected(name ? slot.error() : name.error());
    }
    const auto target = TuneTargetCodec::read(record);
    if (!target) {
        return std::unexpected(target.error());
    }
    return stationFor(*target, *name, *slot);
}

/// Whether the flags, the band and the name length are values that encode
/// writes.
// uses-cert: stamp GOLD 7450-4B8A-401D-CECF
bool hasKnownFields(std::span<const std::uint8_t> record)
{
    return TuneTargetCodec::hasKnownFields(record) &&
           record[kStationHasSlotOffset] <= 1 &&
           record[kStationNameLengthOffset] <= kMaxStationNameBytes;
}

/// All the records of a checked frame, or Corrupt: never part of them.
// uses-cert: stamp GOLD 8BC0-88D0-E5FB-640D
std::expected<StationList, StationBlobError> readRecords(
    std::span<const std::uint8_t> bytes)
{
    StationList list;
    const std::size_t count = bytes[kStationBlobCountOffset];
    for (std::size_t index = 0; index < count; ++index) {
        const auto record = bytes.subspan(
            kStationBlobHeaderBytes + index * kStationRecordBytes,
            kStationRecordBytes);
        if (!hasKnownFields(record)) {
            return std::unexpected(StationBlobError::Corrupt);
        }
        const auto station = stationAt(record);
        if (!station || !list.add(*station)) {
            return std::unexpected(StationBlobError::Corrupt);
        }
    }
    return list;
}

}  // namespace

// uses-cert: stamp GOLD 7396-3ABC-2235-CC30
std::vector<std::uint8_t> StationBlobCodec::encode(const StationList& list)
{
    std::vector<std::uint8_t> bytes{
        kStationBlobVersion,
        static_cast<std::uint8_t>(list.stations().size())};
    for (const Station& station : list.stations()) {
        appendRecord(bytes, station);
    }
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

// uses-cert: stamp GOLD 04DC-4775-9004-58E4
std::expected<StationList, StationBlobError> StationBlobCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    if (const auto frame = checkFrame(bytes); !frame) {
        return std::unexpected(frame.error());
    }
    return readRecords(bytes);
}

}  // namespace svc
