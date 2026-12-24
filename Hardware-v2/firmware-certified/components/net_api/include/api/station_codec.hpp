// uses-cert: stamp-file GOLD 7D7B-D652-B45C-09B1
/// @file
/// JSON of the station endpoints, as the legacy firmware writes and reads it.
///
/// A refused station is a 400 with "missing_field", the only reason the
/// legacy parser gave for a station; a member "name" that is an empty text is
/// "invalid_name", the word the app looks for. What svc::StationError says:
///
///     StationError   what was wrong                      answer
///     OutOfRange     frequency or DAB index              400 missing_field
///     BadStep        FM frequency off the 50 kHz raster  400 missing_field
///     EmptyName      empty name                          400 invalid_name
///     NameTooLong    name over 32 bytes                  400 missing_field
///     BadSlot        preset_slot outside 1-20            400 missing_field
#pragma once

#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "svc/preset_index.hpp"
#include "svc/station.hpp"

namespace api {

/// Positions of a reorder request.
// uses-cert: stamp GOLD E2A9-3972-B693-74AA
struct StationMove {
    /// Position of the station to move.
    svc::PresetIndex from;
    /// Position it goes to.
    svc::PresetIndex to;
};

/// Body of GET /api/stations.
[[nodiscard]] std::string serializeStations(
    std::span<const svc::Station> stations);

/// Body of POST /api/stations. A station the domain refuses is OutOfRange,
/// an empty name apart, which is InvalidName.
/// An optional member that is not a whole number is taken as absent, as the
/// legacy firmware does; one that is too large is OutOfRange.
[[nodiscard]] std::expected<svc::Station, ApiError> parseStation(
    std::string_view body);

/// The position named by the body of POST /api/stations/remove; nothing
/// for a number no list can have.
[[nodiscard]] std::expected<std::optional<svc::PresetIndex>, ApiError>
parseStationIndex(std::string_view body);

/// Body of POST /api/stations/reorder; nothing when a number is one no
/// list can have.
[[nodiscard]] std::expected<std::optional<StationMove>, ApiError>
parseStationMove(std::string_view body);

/// The confirmation word of a reset request, empty when the member is
/// missing or is not a text. InvalidJson or TooLarge for a body that is not
/// one object.
[[nodiscard]] std::expected<std::string, ApiError> parseResetWord(
    std::string_view body);

}  // namespace api
