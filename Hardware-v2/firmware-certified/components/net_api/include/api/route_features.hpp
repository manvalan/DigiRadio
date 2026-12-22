// uses-cert: stamp-file GOLD C73A-4E14-649E-8D82
/// @file
/// The feature each route table stands for, so that a client learns what the
/// radio serves from the tables themselves.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "api/route_table.hpp"

namespace api {

/// A group of routes a client can have screens for, in the order the
/// version answer lists them.
enum class Feature : std::uint8_t {
    Tuner,
    Stations,
    Audio,
    Diag,
    Analog,
    Wifi,
    System,
    Timer,
    Clock,
    RadioTools,
    Dsp,
    Bluetooth,
    Page,
    Update
};

/// The name of each feature, indexed by its value.
constexpr auto kFeatureNames = std::to_array<std::string_view>(
    {"tuner", "stations", "audio", "diag", "analog", "wifi", "system",
     "timer", "clock", "radio_tools", "dsp", "bluetooth", "page", "update"});

/// One route table and its feature.
// uses-cert: stamp GOLD 636E-8F53-2B08-6C4F
struct RouteGroup {
    /// The feature of every row of the table.
    Feature feature;
    /// The table.
    std::span<const ApiRoute> routes;
};

/// Every route table, in the order kApiRouteTable joins them.
constexpr auto kRouteGroups = std::to_array<RouteGroup>({
    {Feature::Tuner, kTunerRoutes},
    {Feature::Audio, kAudioRoutes},
    {Feature::Stations, kStationRoutes},
    {Feature::Diag, kDiagRoutes},
    {Feature::Analog, kAnalogRoutes},
    {Feature::Wifi, kWifiRoutes},
    {Feature::System, kSystemControlRoutes},
    {Feature::Timer, kSleepAlarmRoutes},
    {Feature::Clock, kClockRoutes},
    {Feature::RadioTools, kRadioRoutes},
    {Feature::Dsp, kDspRoutes},
    {Feature::Dsp, kDspEepromRoutes},
    {Feature::Bluetooth, kBluetoothRoutes},
    {Feature::RadioTools, kSlideRoutes},
    {Feature::Page, kRootPageRoutes},
    {Feature::Update, kUpdatePageRoutes},
    {Feature::Wifi, kSetupPageRoutes},
    {Feature::Wifi, kWifiLongRoutes},
    {Feature::Tuner, kTunerLongRoutes},
    {Feature::Bluetooth, kBluetoothLongRoutes},
});

/// Same path and method.
// uses-cert: stamp GOLD 2E9D-453C-370B-FD7D
[[nodiscard]] constexpr bool sameRow(const ApiRoute& left,
                                     const ApiRoute& right)
{
    return left.method == right.method &&
           std::string_view(left.path) == right.path;
}

/// True when the tables of the groups, one after the other, are the table:
/// each of its tables then has exactly one feature.
// uses-cert: stamp GOLD B954-6946-4329-F301
[[nodiscard]] constexpr bool groupsCoverTable(
    std::span<const RouteGroup> groups, std::span<const ApiRoute> table)
{
    std::size_t next = 0;
    for (const RouteGroup& group : groups) {
        for (const ApiRoute& route : group.routes) {
            if (next == table.size() || !sameRow(route, table[next])) {
                return false;
            }
            ++next;
        }
    }
    return next == table.size();
}

static_assert(groupsCoverTable(kRouteGroups, kApiRouteTable),
              "every route table has exactly one feature");

/// The names of the features of the groups that have a row, once each, in
/// the order of Feature.
[[nodiscard]] std::vector<std::string_view> featuresOf(
    std::span<const RouteGroup> groups);

}  // namespace api
