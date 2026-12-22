// uses-cert: stamp-file GOLD C12A-05FD-3085-6855
/// @file
/// The legacy list read station by station.

#include "svc/legacy_stations_codec.hpp"

#include <cstdint>
#include <expected>
#include <limits>
#include <string_view>
#include <utility>

#include "svc/legacy_list_split.hpp"
#include "svc/legacy_station_constants.hpp"
#include "svc/legacy_station_reader.hpp"

namespace svc {

namespace {

/// Adds the station of the object, or counts it as skipped.
// uses-cert: stamp GOLD 467C-1FB3-7F71-F86B
void importObject(std::string_view object, LegacyImport& import)
{
    auto station = readLegacyStation(object);
    if (station && import.list.add(std::move(*station))) {
        return;
    }
    if (import.skipped < std::numeric_limits<std::uint8_t>::max()) {
        ++import.skipped;
    }
}

}  // namespace

// uses-cert: stamp GOLD 4D2C-4D0F-7413-5F55
std::expected<LegacyImport, LegacyDecodeError> LegacyStationsCodec::decode(
    std::string_view json)
{
    if (json.size() > kLegacyStationsMaxBytes) {
        return std::unexpected(LegacyDecodeError::Malformed);
    }
    const auto objects = splitLegacyList(json);
    if (!objects) {
        return std::unexpected(LegacyDecodeError::Malformed);
    }
    LegacyImport import;
    for (const std::string_view object : *objects) {
        importObject(object, import);
    }
    return import;
}

}  // namespace svc
