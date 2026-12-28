// uses-cert: stamp-file GOLD 7D87-F522-6F11-5FB1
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
    Fs,
    Calibration
};

/// The name of each feature, indexed by its value.
constexpr auto kFeatureNames = std::to_array<std::string_view>(
    {"tuner", "stations", "audio", "diag", "analog", "wifi", "system",
     "timer", "clock", "radio_tools", "dsp", "bluetooth", "speaker",
     "page", "update", "battery", "alarms", "electrical", "mixer",
     "mixer_scenes", "eq", "outputs", "fs", "calibration"});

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

/// How many rows of the table pass the test.
template <std::size_t Size, typename Test>
// uses-cert: stamp GOLD BB2F-5E0D-AEAF-0065
[[nodiscard]] constexpr std::size_t countRows(
    const std::array<ApiRoute, Size>& table, Test test)
{
    return static_cast<std::size_t>(std::ranges::count_if(table, test));
}

/// The Count rows of the table that pass the test, in its order.
template <std::size_t Count, std::size_t Size, typename Test>
// uses-cert: stamp GOLD BF3A-0E5B-4A7F-E404
[[nodiscard]] constexpr std::array<ApiRoute, Count> rowsWhere(
    const std::array<ApiRoute, Size>& table, Test test)
{
    std::array<ApiRoute, Count> rows{};
    std::ranges::copy_if(table, rows.begin(), test);
    return rows;
}

/// The Count rows of the table that fail the test, in its order.
template <std::size_t Count, std::size_t Size, typename Test>
// uses-cert: stamp GOLD 9051-11AA-309F-09A5
[[nodiscard]] constexpr std::array<ApiRoute, Count> rowsBut(
    const std::array<ApiRoute, Size>& table, Test test)
{
    std::array<ApiRoute, Count> rows{};
    std::ranges::remove_copy_if(table, rows.begin(), test);
    return rows;
}

/// Every Bluetooth row, the short and the long ones.
constexpr auto kAllBluetoothRoutes =
    joinRows(kBluetoothRoutes, kBluetoothLongRoutes);

/// The routes of the speaker screen: the feature "speaker".
constexpr auto kSpeakerRoutes = rowsWhere<kSpeakerContract.size()>(
    kAllBluetoothRoutes, inSpeakerContract);

/// The routes of the feature "bluetooth": the Bluetooth rows the speaker
/// screen does not call.
constexpr auto kOtherBluetoothRoutes =
    rowsBut<kAllBluetoothRoutes.size() - kSpeakerContract.size()>(
        kAllBluetoothRoutes, inSpeakerContract);

/// True for a row of the mixer screen of the app.
// uses-cert: stamp GOLD F5DE-8CE8-8BC0-1831
[[nodiscard]] constexpr bool isMixerRow(const ApiRoute& route)
{
    return std::string_view(route.path) == kAudioMixerPath;
}

/// How many rows of the DSP table are the mixer's.
constexpr auto kMixerRowCount = countRows(kDspRoutes, isMixerRow);

/// The routes of the mixer screen: the feature "mixer".
constexpr auto kMixerRoutes =
    rowsWhere<kMixerRowCount>(kDspRoutes, isMixerRow);

/// The routes of the DSP table that belong to the feature "dsp".
constexpr auto kOtherDspRoutes =
    rowsBut<kDspRoutes.size() - kMixerRowCount>(kDspRoutes, isMixerRow);

/// The paths of the calibration guided by the app (Architetto 28/12, F3):
/// the antenna curve, the crystal job and xtal-calibrate, which applies the
/// proposal of the job. xtal-measure, which the job replaces, is not one.
constexpr auto kCalibrationPaths = std::to_array<std::string_view>(
    {kTunerCurvePath, kTunerCurveCancelPath, kTunerCurveApplyPath,
     kTunerCurveFactoryPath, kTunerXtalJobPath, kTunerXtalJobCancelPath,
     kTunerXtalJobFactoryPath, kTunerXtalCalibratePath});

/// True for a row of the calibration guided by the app.
// uses-cert: stamp GOLD 8268-37AF-3609-65E7
[[nodiscard]] constexpr bool isCalibrationRow(const ApiRoute& route)
{
    return std::ranges::any_of(
        kCalibrationPaths,
        [&route](std::string_view path) { return path == route.path; });
}

/// How many rows of the extended radio table and of the long tuner table
/// are calibration's.
constexpr auto kShortCalibrationRowCount =
    countRows(kRadioRoutes, isCalibrationRow);
constexpr auto kLongCalibrationRowCount =
    countRows(kTunerLongRoutes, isCalibrationRow);

/// The routes of the feature "calibration", short ones first.
constexpr auto kCalibrationRoutes =
    rowsWhere<kShortCalibrationRowCount + kLongCalibrationRowCount>(
        joinRows(kRadioRoutes, kTunerLongRoutes), isCalibrationRow);

/// The extended radio routes of the feature "radio_tools".
constexpr auto kOtherRadioRoutes =
    rowsBut<kRadioRoutes.size() - kShortCalibrationRowCount>(
        kRadioRoutes, isCalibrationRow);

/// The long tuner routes of the feature "tuner".
constexpr auto kOtherTunerLongRoutes =
    rowsBut<kTunerLongRoutes.size() - kLongCalibrationRowCount>(
        kTunerLongRoutes, isCalibrationRow);

/// One route table and its feature.
// uses-cert: stamp GOLD 3C76-51E3-2B70-8D31
struct RouteGroup {
    /// The feature of every row of the table.
    Feature feature;
    /// The table.
    std::span<const ApiRoute> routes;
};

/// Every route table; those of Bluetooth, of the DSP, of the extended
/// radio and of the long tuner routes are split by feature.
constexpr auto kRouteGroups = std::to_array<RouteGroup>({
    {Feature::Tuner, kTunerRoutes},
    {Feature::Calibration, kCalibrationRoutes},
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
    {Feature::RadioTools, kOtherRadioRoutes},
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
    {Feature::Tuner, kOtherTunerLongRoutes},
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
