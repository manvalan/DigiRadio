// uses-cert: stamp-file GOLD 119A-B9A2-55B4-3C8B
/// @file
/// Stations to JSON and requests of the station endpoints from JSON.

#include "api/station_codec.hpp"

#include <cstdint>
#include <optional>

#include "api/api_constants.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "json_bounded.hpp"
#include "json_optional.hpp"

namespace api {

namespace {

/// What a station of either band is listed with.
// uses-cert: stamp GOLD 0A3B-61A4-4B8F-B476
struct StationLabel {
    /// Name shown to the listener.
    svc::StationName name;
    /// Preset key, if one is asked.
    std::optional<svc::PresetSlot> slot;
};

/// A refusal of the station domain as a refusal of the request.
template <typename Value>
// uses-cert: stamp GOLD 08AD-662B-5CA9-4886
std::expected<Value, ApiError> asRequest(
    std::expected<Value, svc::StationError> made)
{
    return std::move(made).transform_error(
        [](svc::StationError) { return ApiError::OutOfRange; });
}

/// Writes where a DAB station is.
// uses-cert: stamp GOLD 4A94-7290-14D5-B197
void addDab(JsonBuilder &object, const svc::DabTarget &target)
{
    object.addUnsigned(keys::kDabFreqIndex, target.freqIndex);
    addKnown(object, keys::kDabServiceId, target.serviceId);
    addKnown(object, keys::kDabComponentId, target.componentId);
}

/// One station, members in the legacy order.
// uses-cert: stamp GOLD EEED-1477-FAAA-0B21
JsonBuilder stationObject(const svc::Station &station)
{
    JsonBuilder object;
    object.addText(keys::kName, station.name());
    object.addText(keys::kBand, station.band() == svc::Band::Fm
                                    ? tokens::kBandFm
                                    : tokens::kBandDab);
    if (const auto khz = station.fmKhz()) {
        object.addUnsigned(keys::kFmFrequencyKhz, *khz);
    }
    if (const auto target = station.dabTarget()) {
        addDab(object, *target);
    }
    if (const auto slot = station.presetSlot()) {
        object.addSigned(keys::kPresetSlot, slot->number());
    }
    return object;
}

/// A member that may be left out. Another kind of value counts as left out.
// uses-cert: stamp GOLD 3539-23F6-58A2-7EA3
std::expected<std::optional<std::uint32_t>, ApiError> optionalWord(
    const JsonObject &body, std::string_view name)
{
    const auto number = integerWithin(body, name, kWordRange);
    if (number) {
        return static_cast<std::uint32_t>(*number);
    }
    if (number.error() == ApiError::OutOfRange) {
        return std::unexpected(number.error());
    }
    return std::nullopt;
}

/// The preset key the body asks for, if any.
// uses-cert: stamp GOLD FF9F-94A5-C946-EA24
std::expected<std::optional<svc::PresetSlot>, ApiError> slotOf(
    const JsonObject &body)
{
    const auto number = optionalWord(body, keys::kPresetSlot);
    if (!number) {
        return std::unexpected(number.error());
    }
    if (!*number) {
        return std::nullopt;
    }
    // A number beyond int turns negative, which is no key either.
    return asRequest(svc::PresetSlot::create(static_cast<int>(**number)));
}

/// The name and the preset key of the body.
// uses-cert: stamp GOLD 23A9-FD1D-A829-6E1B
std::expected<StationLabel, ApiError> labelOf(const JsonObject &body)
{
    const auto text = body.text(keys::kName);
    if (!text) {
        return std::unexpected(text.error());
    }
    const auto name = asRequest(svc::StationName::create(*text));
    if (!name) {
        return std::unexpected(name.error());
    }
    return slotOf(body).transform(
        [&name](auto slot) { return StationLabel{*name, slot}; });
}

/// The FM station of the body.
// uses-cert: stamp GOLD 1C14-BA32-2AFD-5A2F
std::expected<svc::Station, ApiError> fmStation(const JsonObject &body,
                                                const StationLabel &label)
{
    return integerWithin(body, keys::kFmFrequencyKhz, kWordRange)
        .and_then([&label](std::int64_t khz) {
            return asRequest(svc::Station::fm(
                static_cast<std::uint32_t>(khz), label.name, label.slot));
        });
}

/// Where the DAB station of the body is.
// uses-cert: stamp GOLD 6EDC-0326-1A2E-F4BC
std::expected<svc::DabTarget, ApiError> dabTargetOf(const JsonObject &body)
{
    const auto index =
        integerWithin(body, keys::kDabFreqIndex, kDabIndexRange);
    const auto service = optionalWord(body, keys::kDabServiceId);
    const auto component = optionalWord(body, keys::kDabComponentId);
    if (!index || !service || !component) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return svc::DabTarget{static_cast<std::uint8_t>(*index), *service,
                          *component};
}

/// The DAB station of the body.
// uses-cert: stamp GOLD 026E-C6CF-3F26-301E
std::expected<svc::Station, ApiError> dabStation(const JsonObject &body,
                                                 const StationLabel &label)
{
    return dabTargetOf(body).and_then([&label](const svc::DabTarget &target) {
        return asRequest(
            svc::Station::dab(target, label.name, label.slot));
    });
}

/// The station of the band the body names.
// uses-cert: stamp GOLD 3FB3-99F0-258D-B548
std::expected<svc::Station, ApiError> stationOf(const JsonObject &body)
{
    const auto band = body.text(keys::kBand);
    const auto label = labelOf(body);
    if (!band || !label) {
        return std::unexpected(ApiError::MissingField);
    }
    if (*band == tokens::kBandFm) {
        return fmStation(body, *label);
    }
    if (*band == tokens::kBandDab) {
        return dabStation(body, *label);
    }
    return std::unexpected(ApiError::MissingField);
}

/// The position a member names.
// uses-cert: stamp GOLD AAD7-C553-6319-C316
std::expected<std::size_t, ApiError> positionOf(const JsonObject &body,
                                                std::string_view name)
{
    return integerWithin(body, name, kWordRange)
        .transform([](std::int64_t number) {
            return static_cast<std::size_t>(number);
        });
}

/// The position of a remove request.
// uses-cert: stamp GOLD 16EA-0836-44ED-40FC
std::expected<std::size_t, ApiError> indexOf(const JsonObject &body)
{
    return positionOf(body, keys::kIndex);
}

/// The two positions of a reorder request.
// uses-cert: stamp GOLD E8EC-12A3-7E25-74BD
std::expected<StationMove, ApiError> moveOf(const JsonObject &body)
{
    const auto from = positionOf(body, keys::kFrom);
    const auto to = positionOf(body, keys::kTo);
    if (!from || !to) {
        return std::unexpected(ApiError::MissingField);
    }
    return StationMove{*from, *to};
}

/// The confirmation word of a reset request.
// uses-cert: stamp GOLD A5A8-CFD3-B1E4-E414
std::expected<std::string, ApiError> wordOf(const JsonObject &body)
{
    return body.text(keys::kConfirm).value_or(std::string());
}

}  // namespace

// uses-cert: stamp GOLD 437C-A496-8C06-F55B
std::string serializeStations(std::span<const svc::Station> stations)
{
    JsonArrayBuilder list;
    for (const svc::Station &station : stations) {
        list.addObject(stationObject(station));
    }
    JsonBuilder body;
    body.addArray(keys::kStations, list);
    return body.str();
}

// uses-cert: stamp GOLD 0A33-65C8-773F-12A8
std::expected<svc::Station, ApiError> parseStation(std::string_view body)
{
    return JsonReader::parse(body).and_then(stationOf);
}

// uses-cert: stamp GOLD 0990-DFB3-2C9E-1363
std::expected<std::size_t, ApiError> parseStationIndex(std::string_view body)
{
    return JsonReader::parse(body).and_then(indexOf);
}

// uses-cert: stamp GOLD 3EE3-0B96-0D76-B09C
std::expected<StationMove, ApiError> parseStationMove(std::string_view body)
{
    return JsonReader::parse(body).and_then(moveOf);
}

// uses-cert: stamp GOLD 0455-5FE7-CB3B-E305
std::expected<std::string, ApiError> parseResetWord(std::string_view body)
{
    return JsonReader::parse(body).and_then(wordOf);
}

}  // namespace api
