// uses-cert: stamp-file GOLD F211-822B-9C02-D4D5
/// @file
/// The rules of this firmware applied to one legacy station.

#include "svc/legacy_station_reader.hpp"

#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>
#include <utility>

#include "svc/legacy_station_constants.hpp"
#include "svc/legacy_station_json.hpp"
#include "svc/station_constants.hpp"
#include "svc/utf8_text.hpp"

namespace svc {

namespace {

// uses-cert: stamp GOLD 7FFE-8CBB-4851-BE51
std::optional<StationName> nameOf(const LegacyStationJson& json)
{
    const auto text = json.text(kLegacyNameField);
    if (!text || !isPrintableUtf8(*text)) {
        return std::nullopt;
    }
    const auto name = StationName::make(*text);
    return name ? std::optional(*name) : std::nullopt;
}

/// The preset key, if any; an error when the number is no key.
// uses-cert: stamp GOLD 0A7E-3B2F-999B-DE71
std::expected<std::optional<PresetSlot>, StationError> slotOf(
    const LegacyStationJson& json)
{
    const auto number = json.number(kLegacySlotField);
    if (!number) {
        return std::nullopt;
    }
    return PresetSlot::make(static_cast<int>(*number));
}

/// The service of a DAB station and its component, when both are usable.
// uses-cert: stamp GOLD 82F9-B050-CADD-826B
DabTarget targetOf(const LegacyStationJson& json,
                   radio::DabChannel channel)
{
    DabTarget target{channel, json.number(kLegacyServiceField)};
    const auto component = json.number(kLegacyComponentField);
    if (target.serviceId && component &&
        *component <= kLegacyMaxComponentId) {
        target.componentId = component;
    }
    return target;
}

// uses-cert: stamp GOLD F8DD-616A-7467-D89F
std::optional<Station> dabStation(const LegacyStationJson& json,
                                  StationName name,
                                  std::optional<PresetSlot> slot)
{
    const auto index = json.number(kLegacyDabIndexField);
    if (!index) {
        return std::nullopt;
    }
    const auto channel = radio::DabChannel::fromIndex(*index);
    if (!channel) {
        return std::nullopt;
    }
    const auto station = Station::dab(targetOf(json, *channel),
                                      std::move(name), slot);
    return station ? std::optional(*station) : std::nullopt;
}

// uses-cert: stamp GOLD 4192-8583-EB3B-5E11
std::optional<Station> fmStation(const LegacyStationJson& json,
                                 StationName name,
                                 std::optional<PresetSlot> slot)
{
    const auto khz = json.number(kLegacyFmKhzField);
    if (!khz) {
        return std::nullopt;
    }
    const core::Frequency<core::kHz> frequency{
        static_cast<std::int32_t>(*khz)};
    const auto station = Station::fm(frequency, std::move(name), slot);
    return station ? std::optional(*station) : std::nullopt;
}

// uses-cert: stamp GOLD D220-E065-D006-DEDB
std::optional<Station> tunedStation(const LegacyStationJson& json,
                                    StationName name,
                                    std::optional<PresetSlot> slot)
{
    const auto band = json.text(kLegacyBandField);
    if (band == kLegacyFmBand) {
        return fmStation(json, std::move(name), slot);
    }
    if (band == kLegacyDabBand) {
        return dabStation(json, std::move(name), slot);
    }
    return std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD 5D8F-0FC1-13E9-7504
std::optional<Station> readLegacyStation(std::string_view object)
{
    const LegacyStationJson json(object);
    auto name = nameOf(json);
    const auto slot = slotOf(json);
    if (!name || !slot) {
        return std::nullopt;
    }
    return tunedStation(json, std::move(*name), *slot);
}

}  // namespace svc
