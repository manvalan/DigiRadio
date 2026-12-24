// uses-cert: stamp-file GOLD 4875-EC0E-D517-64AA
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
// uses-cert: stamp GOLD 5F1B-90C5-A87F-7A3F
struct StationLabel {
    /// Name shown to the listener.
    svc::StationName name;
    /// Preset key, if one is asked.
    std::optional<svc::PresetSlot> slot;
};

/// A refusal of the station domain as a refusal of the request.
template <typename Value>
// uses-cert: stamp GOLD 759A-06D1-CAE7-6456
std::expected<Value, ApiError> asRequest(
    std::expected<Value, svc::StationError> made)
{
    return std::move(made).transform_error(
        [](svc::StationError) { return ApiError::OutOfRange; });
}

/// The name a text spells: InvalidName when it is empty.
// uses-cert: stamp GOLD 89AC-A5A0-A74F-DCC9
std::expected<svc::StationName, ApiError> nameOf(std::string_view text)
{
    return svc::StationName::make(text).transform_error(
        [](svc::StationError error) {
            return error == svc::StationError::EmptyName
                       ? ApiError::InvalidName
                       : ApiError::OutOfRange;
        });
}

/// Writes where a DAB station is.
// uses-cert: stamp GOLD 8816-F580-B665-B517
void addDab(JsonBuilder &object, const svc::DabTarget &target)
{
    object.addUnsigned(keys::kDabFreqIndex, target.channel.index().value());
    addKnown(object, keys::kDabServiceId, target.serviceId);
    addKnown(object, keys::kDabComponentId, target.componentId);
}

/// One station, members in the legacy order.
// uses-cert: stamp GOLD 000D-C8DE-DC2A-B403
JsonBuilder stationObject(const svc::Station &station)
{
    JsonBuilder object;
    object.addText(keys::kName, station.name());
    object.addText(keys::kBand, station.band() == radio::Band::Fm
                                    ? tokens::kBandFm
                                    : tokens::kBandDab);
    if (const auto frequency = station.fmFrequency()) {
        object.addUnsigned(keys::kFmFrequencyKhz,
            static_cast<std::uint32_t>(frequency->value()));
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
// uses-cert: stamp GOLD 04EF-1909-CA7E-C1C6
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
// uses-cert: stamp GOLD F57E-4BF6-7726-4130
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
    return asRequest(svc::PresetSlot::make(static_cast<int>(**number)));
}

/// The name and the preset key of the body.
// uses-cert: stamp GOLD 3BE4-EFD4-AEA5-6B8A
std::expected<StationLabel, ApiError> labelOf(const JsonObject &body)
{
    const auto text = body.text(keys::kName);
    if (!text) {
        return std::unexpected(text.error());
    }
    const auto name = nameOf(*text);
    if (!name) {
        return std::unexpected(name.error());
    }
    return slotOf(body).transform(
        [&name](auto slot) { return StationLabel{*name, slot}; });
}

/// The FM station of the body.
// uses-cert: stamp GOLD CA6F-A347-DE4E-E3DC
std::expected<svc::Station, ApiError> fmStation(const JsonObject &body,
                                                const StationLabel &label)
{
    return integerWithin(body, keys::kFmFrequencyKhz, kWordRange)
        .and_then([&label](std::int64_t khz) {
            const core::Frequency<core::kHz> frequency{
                static_cast<std::int32_t>(khz)};
            return asRequest(
                svc::Station::fm(frequency, label.name, label.slot));
        });
}

/// Where the DAB station of the body is.
// uses-cert: stamp GOLD D034-E44C-A13D-ABF9
std::expected<svc::DabTarget, ApiError> dabTargetOf(const JsonObject &body)
{
    const auto index =
        integerWithin(body, keys::kDabFreqIndex, kDabIndexRange);
    const auto service = optionalWord(body, keys::kDabServiceId);
    const auto component = optionalWord(body, keys::kDabComponentId);
    if (!index || !service || !component) {
        return std::unexpected(ApiError::OutOfRange);
    }
    const auto channel =
        radio::DabChannel::fromIndex(static_cast<std::size_t>(*index));
    if (!channel) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return svc::DabTarget{*channel, *service, *component};
}

/// The DAB station of the body.
// uses-cert: stamp GOLD 5431-25A3-6332-AA5B
std::expected<svc::Station, ApiError> dabStation(const JsonObject &body,
                                                 const StationLabel &label)
{
    return dabTargetOf(body).and_then([&label](const svc::DabTarget &target) {
        return asRequest(
            svc::Station::dab(target, label.name, label.slot));
    });
}

/// The station of the band the body names.
// uses-cert: stamp GOLD 67DD-4A0C-B16D-BC76
std::expected<svc::Station, ApiError> stationOf(const JsonObject &body)
{
    const auto label = labelOf(body);
    if (!label) {
        return std::unexpected(label.error());
    }
    const auto band = body.text(keys::kBand);
    if (!band) {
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

/// The number a member names.
// uses-cert: stamp GOLD B575-4603-A792-3677
std::expected<std::size_t, ApiError> positionOf(const JsonObject &body,
                                                std::string_view name)
{
    return integerWithin(body, name, kWordRange)
        .transform([](std::int64_t number) {
            return static_cast<std::size_t>(number);
        });
}

/// The position as one of a list, or nothing beyond every list.
// uses-cert: stamp GOLD 3345-20FF-7CE3-779C
std::optional<svc::PresetIndex> inList(std::size_t position)
{
    const auto index = svc::PresetIndex::make(position);
    return index ? std::optional(*index) : std::nullopt;
}

/// The position of a remove request.
// uses-cert: stamp GOLD 6246-E9D9-9C19-1667
std::expected<std::optional<svc::PresetIndex>, ApiError> indexOf(
    const JsonObject &body)
{
    return positionOf(body, keys::kIndex).transform(inList);
}

/// The two positions of a reorder request.
// uses-cert: stamp GOLD 8DAE-306E-5452-9F2B
std::expected<std::optional<StationMove>, ApiError> moveOf(
    const JsonObject &body)
{
    const auto from = positionOf(body, keys::kFrom);
    const auto to = positionOf(body, keys::kTo);
    if (!from || !to) {
        return std::unexpected(ApiError::MissingField);
    }
    const auto source = inList(*from);
    const auto target = inList(*to);
    if (!source || !target) {
        return std::nullopt;
    }
    return StationMove{*source, *target};
}

/// The confirmation word of a reset request.
// uses-cert: stamp GOLD 01D9-4C93-FA23-3752
std::expected<std::string, ApiError> wordOf(const JsonObject &body)
{
    return body.text(keys::kConfirm).value_or(std::string());
}

}  // namespace

// uses-cert: stamp GOLD F683-EB64-C47D-8DB7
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

// uses-cert: stamp GOLD B7BF-7F56-2900-2FF8
std::expected<svc::Station, ApiError> parseStation(std::string_view body)
{
    return JsonReader::parse(body).and_then(stationOf);
}

// uses-cert: stamp GOLD 7F8F-AC08-5829-DDE1
std::expected<std::optional<svc::PresetIndex>, ApiError> parseStationIndex(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(indexOf);
}

// uses-cert: stamp GOLD 9B8C-137B-C7BA-ECCC
std::expected<std::optional<StationMove>, ApiError> parseStationMove(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(moveOf);
}

// uses-cert: stamp GOLD C78A-EF96-ED24-80D8
std::expected<std::string, ApiError> parseResetWord(std::string_view body)
{
    return JsonReader::parse(body).and_then(wordOf);
}

}  // namespace api
