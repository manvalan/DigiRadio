// uses-cert: stamp-file GOLD 32F4-5C9C-6985-B81C
/// @file
/// Byte layout of the stored station list.

#include "svc/station_blob_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string_view>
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

// uses-cert: stamp GOLD C84F-4A06-EBEB-1E54
std::expected<StationList, StationBlobError> StationBlobCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.empty()) {
        return std::unexpected(StationBlobError::Corrupt);
    }
    if (bytes[kStationBlobVersionOffset] != kStationBlobVersion) {
        return std::unexpected(StationBlobError::UnknownVersion);
    }
    return StationList{};
}

}  // namespace svc
