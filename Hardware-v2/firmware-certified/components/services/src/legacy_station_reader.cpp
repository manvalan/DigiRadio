// uses-cert: stamp-file GOLD 745F-7D40-258A-CAB6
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

// uses-cert: stamp GOLD F4D7-0459-A6FA-96B0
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
// uses-cert: stamp GOLD 526A-FD2F-BAC9-183D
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
// uses-cert: stamp GOLD 5B66-21F8-9AC1-5A59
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

// uses-cert: stamp GOLD 3089-32CA-715D-43B6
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

// uses-cert: stamp GOLD 8585-BAB4-896F-1F48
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

// uses-cert: stamp GOLD A52A-D988-E24D-550A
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

// uses-cert: stamp GOLD 7DC8-3671-D768-26CE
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
