// uses-cert: stamp-file GOLD D37D-AF01-F1CE-B5BD
/// @file
/// Byte layout of the stored station list.

#include "svc/station_blob_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include "ble_maint/crc32.hpp"
#include "svc/station_constants.hpp"

namespace svc {

namespace {

/// Appends the value as little-endian bytes.
// uses-cert: stamp GOLD C198-DEBF-38A9-5838
void appendWord(std::vector<std::uint8_t>& out, std::uint32_t value)
{
    for (std::size_t index = 0; index < kStationBlobWordBytes; ++index) {
        out.push_back(static_cast<std::uint8_t>(
            value >> (index * kStationBlobByteBits)));
    }
}

/// Appends a presence flag and the value, zero when there is none.
// uses-cert: stamp GOLD 8C27-DC3D-62D3-BD88
void appendOptionalWord(std::vector<std::uint8_t>& out,
                        std::optional<std::uint32_t> value)
{
    out.push_back(static_cast<std::uint8_t>(value.has_value()));
    appendWord(out, value.value_or(0));
}

/// Appends the preset key: flag and number.
// uses-cert: stamp GOLD 1BB6-2A41-94DC-6057
void appendSlot(std::vector<std::uint8_t>& out,
                std::optional<PresetSlot> slot)
{
    out.push_back(static_cast<std::uint8_t>(slot.has_value()));
    out.push_back(
        static_cast<std::uint8_t>(slot ? slot->number() : 0));
}

/// Appends the length of the name and the name, padded with zeros.
// uses-cert: stamp GOLD 3386-C768-6FE1-483D
void appendName(std::vector<std::uint8_t>& out, std::string_view name)
{
    out.push_back(static_cast<std::uint8_t>(name.size()));
    out.insert(out.end(), name.begin(), name.end());
    out.insert(out.end(), kMaxStationNameBytes - name.size(), 0);
}

/// Appends the fixed-length record of the station.
// uses-cert: stamp GOLD EC88-DAFD-087F-98A2
void appendRecord(std::vector<std::uint8_t>& out, const Station& station)
{
    const DabTarget dab = station.dabTarget().value_or(DabTarget{});
    out.push_back(static_cast<std::uint8_t>(station.band()));
    appendWord(out, station.fmKhz().value_or(dab.freqIndex));
    appendOptionalWord(out, dab.serviceId);
    appendOptionalWord(out, dab.componentId);
    appendSlot(out, station.presetSlot());
    appendName(out, station.name());
}

/// The little-endian number at the start of the bytes.
// uses-cert: stamp GOLD B69A-27DD-8185-24EC
std::uint32_t readWord(std::span<const std::uint8_t> bytes)
{
    std::uint32_t value = 0;
    for (std::size_t index = 0; index < kStationBlobWordBytes; ++index) {
        value |= static_cast<std::uint32_t>(bytes[index])
                 << (index * kStationBlobByteBits);
    }
    return value;
}

/// Checks that the count is possible and the length is the one it implies.
// uses-cert: stamp GOLD 132C-C8E0-56BE-3044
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
// uses-cert: stamp GOLD 6911-4620-3541-66CD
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
    if (ble_maint::crc32(bytes.first(body)) != readWord(bytes.subspan(body))) {
        return std::unexpected(StationBlobError::Corrupt);
    }
    return {};
}

/// The preset key of the record, none, or why its number is refused.
// uses-cert: stamp GOLD 2699-00D2-6DA9-FB14
std::expected<std::optional<PresetSlot>, StationError> slotAt(
    std::span<const std::uint8_t> record)
{
    if (record[kStationHasSlotOffset] == 0) {
        return std::nullopt;
    }
    return PresetSlot::create(record[kStationSlotOffset]);
}

/// The optional field whose flag is at that offset, followed by its value.
// uses-cert: stamp GOLD 1843-E7A9-D31A-F41F
std::optional<std::uint32_t> optionalWordAt(
    std::span<const std::uint8_t> record, std::size_t flagOffset)
{
    if (record[flagOffset] == 0) {
        return std::nullopt;
    }
    return readWord(record.subspan(flagOffset + 1));
}

/// The DAB station of the record; an index beyond a byte is refused before
/// it could be shortened into a valid one.
// uses-cert: stamp GOLD 8EFF-A49D-6FC8-5683
std::expected<Station, StationError> dabAt(
    std::span<const std::uint8_t> record, const StationName& name,
    std::optional<PresetSlot> slot)
{
    const std::uint32_t index =
        readWord(record.subspan(kStationTargetOffset));
    if (!std::in_range<std::uint8_t>(index)) {
        return std::unexpected(StationError::OutOfRange);
    }
    return Station::dab({static_cast<std::uint8_t>(index),
                         optionalWordAt(record, kStationHasSidOffset),
                         optionalWordAt(record, kStationHasCidOffset)},
                        name, slot);
}

/// The station of the record, through the checks of the Station factories.
// uses-cert: stamp GOLD 4D43-9C8A-D05F-BE57
std::expected<Station, StationError> stationAt(
    std::span<const std::uint8_t> record)
{
    const auto name = StationName::create(
        {reinterpret_cast<const char*>(&record[kStationNameOffset]),
         record[kStationNameLengthOffset]});
    const auto slot = slotAt(record);
    if (!name || !slot) {
        return std::unexpected(name ? slot.error() : name.error());
    }
    if (record[kStationBandOffset] == static_cast<std::uint8_t>(Band::Dab)) {
        return dabAt(record, *name, *slot);
    }
    return Station::fm(readWord(record.subspan(kStationTargetOffset)), *name,
                       *slot);
}

/// Whether the flags, the band and the name length are values that encode
/// writes; an FM record has no service and no component.
// uses-cert: stamp GOLD EFF7-5C43-E3D1-D321
bool hasKnownFields(std::span<const std::uint8_t> record)
{
    const std::uint8_t band = record[kStationBandOffset];
    const std::uint8_t sid = record[kStationHasSidOffset];
    const std::uint8_t cid = record[kStationHasCidOffset];
    const bool idsFit = band == static_cast<std::uint8_t>(Band::Dab)
                            ? sid <= 1 && cid <= 1
                            : sid == 0 && cid == 0;
    return band <= static_cast<std::uint8_t>(Band::Dab) && idsFit &&
           record[kStationHasSlotOffset] <= 1 &&
           record[kStationNameLengthOffset] <= kMaxStationNameBytes;
}

/// All the records of a checked frame, or Corrupt: never part of them.
// uses-cert: stamp GOLD DD8D-2BC9-D138-2BD3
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

// uses-cert: stamp GOLD 004C-7BFE-FB27-F98F
std::vector<std::uint8_t> StationBlobCodec::encode(const StationList& list)
{
    std::vector<std::uint8_t> bytes{
        kStationBlobVersion,
        static_cast<std::uint8_t>(list.stations().size())};
    for (const Station& station : list.stations()) {
        appendRecord(bytes, station);
    }
    appendWord(bytes, ble_maint::crc32(bytes));
    return bytes;
}

// uses-cert: stamp GOLD A21B-A37C-3993-35E7
std::expected<StationList, StationBlobError> StationBlobCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    if (const auto frame = checkFrame(bytes); !frame) {
        return std::unexpected(frame.error());
    }
    return readRecords(bytes);
}

}  // namespace svc
