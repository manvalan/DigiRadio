// uses-cert: stamp-file GOLD 2388-3978-8A8B-8390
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

// uses-cert: stamp GOLD 0969-CA4C-4F35-06A4
std::optional<StationName> nameOf(const LegacyStationJson& json)
{
    const auto text = json.text(kLegacyNameField);
    if (!text || !isPrintableUtf8(*text)) {
        return std::nullopt;
    }
    const auto name = StationName::create(*text);
    return name ? std::optional(*name) : std::nullopt;
}

/// The preset key, if any; an error when the number is no key.
// uses-cert: stamp GOLD 2984-17E3-CD35-B2B4
std::expected<std::optional<PresetSlot>, StationError> slotOf(
    const LegacyStationJson& json)
{
    const auto number = json.number(kLegacySlotField);
    if (!number) {
        return std::nullopt;
    }
    return PresetSlot::create(static_cast<int>(*number));
}

/// The service of a DAB station and its component, when both are usable.
// uses-cert: stamp GOLD 9EB6-ADD8-57A9-6491
DabTarget targetOf(const LegacyStationJson& json, std::uint8_t index)
{
    DabTarget target{index, json.number(kLegacyServiceField)};
    const auto component = json.number(kLegacyComponentField);
    if (target.serviceId && component &&
        *component <= kLegacyMaxComponentId) {
        target.componentId = component;
    }
    return target;
}

// uses-cert: stamp GOLD 31F7-13E8-6502-FCC7
std::optional<Station> dabStation(const LegacyStationJson& json,
                                  StationName name,
                                  std::optional<PresetSlot> slot)
{
    const auto index = json.number(kLegacyDabIndexField);
    if (!index || *index > kDabMaxFreqIndex) {
        return std::nullopt;
    }
    const auto station =
        Station::dab(targetOf(json, static_cast<std::uint8_t>(*index)),
                     std::move(name), slot);
    return station ? std::optional(*station) : std::nullopt;
}

// uses-cert: stamp GOLD FC6F-06E5-C1F9-D712
std::optional<Station> fmStation(const LegacyStationJson& json,
                                 StationName name,
                                 std::optional<PresetSlot> slot)
{
    const auto khz = json.number(kLegacyFmKhzField);
    if (!khz) {
        return std::nullopt;
    }
    const auto station = Station::fm(*khz, std::move(name), slot);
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
