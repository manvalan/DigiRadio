// uses-cert: stamp-file GOLD F700-9C87-B461-A5FF
/// @file
/// The feature each route table stands for, and the features the composition
/// registered, so that a client learns what the radio serves.
#pragma once

#include <algorithm>
#include <array>
#include <bitset>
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
    Speaker,
    Page,
    Update,
    Battery,
    Alarms,
    Electrical,
    Mixer,
    MixerScenes,
    Eq,
    Outputs,
    Fs
};

/// The name of each feature, indexed by its value.
constexpr auto kFeatureNames = std::to_array<std::string_view>(
    {"tuner", "stations", "audio", "diag", "analog", "wifi", "system",
     "timer", "clock", "radio_tools", "dsp", "bluetooth", "speaker",
     "page", "update", "battery", "alarms", "electrical", "mixer",
     "mixer_scenes", "eq", "outputs", "fs"});

/// Same path and method.
// uses-cert: stamp GOLD 31B4-EE96-7FF2-1822
[[nodiscard]] constexpr bool sameRow(const ApiRoute& left,
                                     const ApiRoute& right)
{
    return left.method == right.method &&
           std::string_view(left.path) == right.path;
}

/// The rows the speaker screen of the app calls, as its contract lists
/// them; the command of each is the one of its Bluetooth table.
constexpr auto kSpeakerContract = std::to_array<ApiRoute>({
    {kBtStatusPath, boot::HttpMethod::Get, {}},
    {kBtSpeakerPath, boot::HttpMethod::Get, {}},
    {kBtScanPath, boot::HttpMethod::Post, {}},
    {kBtConnectPath, boot::HttpMethod::Post, {}},
    {kBtReconnectPath, boot::HttpMethod::Post, {}},
    {kBtDisconnectPath, boot::HttpMethod::Post, {}},
    {kBtSpeakerPath, boot::HttpMethod::Delete, {}},
});

/// True for a row of the contract of the speaker screen.
// uses-cert: stamp GOLD 38E1-C662-04B1-C154
[[nodiscard]] constexpr bool inSpeakerContract(const ApiRoute& route)
{
    return std::ranges::any_of(kSpeakerContract, [&route](const auto& row) {
        return sameRow(row, route);
    });
}

/// Every Bluetooth row, the short and the long ones.
constexpr auto kAllBluetoothRoutes =
    joinRows(kBluetoothRoutes, kBluetoothLongRoutes);

/// The Bluetooth rows of the speaker screen.
// uses-cert: stamp GOLD 69BD-D5D8-04CB-5DEE
[[nodiscard]] constexpr auto speakerRows()
{
    std::array<ApiRoute, kSpeakerContract.size()> rows{};
    std::ranges::copy_if(kAllBluetoothRoutes, rows.begin(),
                         inSpeakerContract);
    return rows;
}

/// The Bluetooth rows the speaker screen does not call.
// uses-cert: stamp GOLD 0499-62C9-A372-E794
[[nodiscard]] constexpr auto otherBluetoothRows()
{
    std::array<ApiRoute,
               kAllBluetoothRoutes.size() - kSpeakerContract.size()>
        rows{};
    std::ranges::remove_copy_if(kAllBluetoothRoutes, rows.begin(),
                                inSpeakerContract);
    return rows;
}

/// The routes of the speaker screen: the feature "speaker".
constexpr auto kSpeakerRoutes = speakerRows();

/// The routes of the feature "bluetooth".
constexpr auto kOtherBluetoothRoutes = otherBluetoothRows();

/// True for a row of the mixer screen of the app.
// uses-cert: stamp GOLD F5DE-8CE8-8BC0-1831
[[nodiscard]] constexpr bool isMixerRow(const ApiRoute& route)
{
    return std::string_view(route.path) == kAudioMixerPath;
}

/// How many rows of the DSP table are the mixer's.
constexpr auto kMixerRowCount = static_cast<std::size_t>(
    std::ranges::count_if(kDspRoutes, isMixerRow));

/// The mixer rows of the DSP table.
// uses-cert: stamp GOLD A108-518E-ED09-FD4E
[[nodiscard]] constexpr auto mixerRows()
{
    std::array<ApiRoute, kMixerRowCount> rows{};
    std::ranges::copy_if(kDspRoutes, rows.begin(), isMixerRow);
    return rows;
}

/// The rows of the DSP table that are not the mixer's.
// uses-cert: stamp GOLD EB77-953B-5F5D-D77B
[[nodiscard]] constexpr auto otherDspRows()
{
    std::array<ApiRoute, kDspRoutes.size() - kMixerRowCount> rows{};
    std::ranges::remove_copy_if(kDspRoutes, rows.begin(), isMixerRow);
    return rows;
}

/// The routes of the mixer screen: the feature "mixer".
constexpr auto kMixerRoutes = mixerRows();

/// The routes of the DSP table that belong to the feature "dsp".
constexpr auto kOtherDspRoutes = otherDspRows();

/// One route table and its feature.
// uses-cert: stamp GOLD 3C76-51E3-2B70-8D31
struct RouteGroup {
    /// The feature of every row of the table.
    Feature feature;
    /// The table.
    std::span<const ApiRoute> routes;
};

/// Every route table; those of Bluetooth and of the DSP are split by
/// feature.
constexpr auto kRouteGroups = std::to_array<RouteGroup>({
    {Feature::Tuner, kTunerRoutes},
    {Feature::Audio, kAudioRoutes},
    {Feature::Stations, kStationRoutes},
    {Feature::Diag, kDiagRoutes},
    {Feature::Analog, kAnalogRoutes},
    {Feature::Wifi, kWifiRoutes},
    {Feature::System, kSystemControlRoutes},
    {Feature::Battery, kBatteryRoutes},
    {Feature::Timer, kSleepRoutes},
    {Feature::Alarms, kAlarmRoutes},
    {Feature::Electrical, kElectricalRoutes},
    {Feature::Fs, kFsRoutes},
    {Feature::Clock, kClockRoutes},
    {Feature::RadioTools, kRadioRoutes},
    {Feature::Dsp, kOtherDspRoutes},
    {Feature::Mixer, kMixerRoutes},
    {Feature::MixerScenes, kSceneRoutes},
    {Feature::Eq, kEqualizerRoutes},
    {Feature::Outputs, kOutputRoutes},
    {Feature::Dsp, kDspEepromRoutes},
    {Feature::Speaker, kSpeakerRoutes},
    {Feature::Bluetooth, kOtherBluetoothRoutes},
    {Feature::RadioTools, kSlideRoutes},
    {Feature::Page, kRootPageRoutes},
    {Feature::Update, kUpdatePageRoutes},
    {Feature::Wifi, kSetupPageRoutes},
    {Feature::Wifi, kWifiLongRoutes},
    {Feature::Tuner, kTunerLongRoutes},
});

/// How many rows of the groups are this one.
// uses-cert: stamp GOLD AA15-96C2-FD16-D739
[[nodiscard]] constexpr std::size_t timesGrouped(
    std::span<const RouteGroup> groups, const ApiRoute& route)
{
    std::size_t times = 0;
    for (const RouteGroup& group : groups) {
        times += static_cast<std::size_t>(std::ranges::count_if(
            group.routes, [&route](const ApiRoute& other) {
                return sameRow(route, other);
            }));
    }
    return times;
}

/// True when the groups hold the rows of the table and no other, each row
/// once: each route then has exactly one feature.
// uses-cert: stamp GOLD 17EF-7EF3-6D00-3DBD
[[nodiscard]] constexpr bool groupsCoverTable(
    std::span<const RouteGroup> groups, std::span<const ApiRoute> table)
{
    std::size_t rows = 0;
    for (const RouteGroup& group : groups) {
        rows += group.routes.size();
    }
    return rows == table.size() &&
           std::ranges::all_of(table, [groups](const ApiRoute& route) {
               return timesGrouped(groups, route) == 1;
           });
}

static_assert(groupsCoverTable(kRouteGroups, kApiRouteTable),
              "every route has exactly one feature");

/// The features of the groups the composition registered. A group is added
/// when its routes are, before the server answers; a table that exists but
/// was not registered is not a feature of the radio.
// uses-cert: stamp GOLD 62BB-65A2-6B23-1732
class ComposedFeatures {
public:
    /// Nothing composed yet.
    ComposedFeatures() = default;

    /// The features of these groups.
    // uses-cert: stamp GOLD 3B8F-4389-D504-5313
    explicit ComposedFeatures(std::span<const RouteGroup> groups) noexcept
    {
        add(groups);
    }

    /// Adds the feature of every group that has a row.
    void add(std::span<const RouteGroup> groups) noexcept;

    /// The names of the composed features, once each, in the order of
    /// Feature.
    [[nodiscard]] std::vector<std::string_view> names() const;

private:
    std::bitset<kFeatureNames.size()> present_;
};

}  // namespace api
