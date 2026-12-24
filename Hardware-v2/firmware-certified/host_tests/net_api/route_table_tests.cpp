// uses-cert: stamp-file GOLD 38CF-E794-9BB6-9941
/// @file
/// The checks of the route table, on tables that break them.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>

#include "api/route_table.hpp"

namespace {

using api::ApiRoute;
using boot::HttpMethod;
using commands::CommandId;

}  // namespace

// uses-cert: stamp GOLD 2426-2550-95AF-F47A
TEST(RouteTable, AGetThatChangesStateIsFound)
{
    constexpr std::array<ApiRoute, 1> routes{
        {{"/api/x", HttpMethod::Get, CommandId::RadioControl}}};

    EXPECT_FALSE(api::getRoutesReadOnly(routes));
}

// uses-cert: stamp GOLD 1138-CC6F-4BEC-95EE
TEST(RouteTable, APostThatChangesStateIsAccepted)
{
    constexpr std::array<ApiRoute, 1> routes{
        {{"/api/x", HttpMethod::Post, CommandId::RadioControl}}};

    EXPECT_TRUE(api::getRoutesReadOnly(routes));
}

// uses-cert: stamp GOLD A1D0-208C-3A3E-1860
TEST(RouteTable, AGetWithAnUnknownCommandIsFound)
{
    const std::array<ApiRoute, 1> routes{
        {{"/api/x", HttpMethod::Get,
          static_cast<CommandId>(commands::kCommandCount)}}};

    EXPECT_FALSE(api::getRoutesReadOnly(routes));
    EXPECT_FALSE(api::routesAllowedOverHttp(routes));
}

// uses-cert: stamp GOLD AAE5-2B50-2FFA-4F1C
TEST(RouteTable, TheSamePathAndMethodTwiceIsFound)
{
    constexpr std::array<ApiRoute, 2> routes{
        {{"/api/x", HttpMethod::Get, CommandId::RadioRead},
         {"/api/x", HttpMethod::Get, CommandId::AudioRead}}};

    EXPECT_FALSE(api::routesUnique(routes));
}

// uses-cert: stamp GOLD 8BDD-F24D-B689-E7B2
TEST(RouteTable, TheSamePathWithTwoMethodsIsAccepted)
{
    constexpr std::array<ApiRoute, 2> routes{
        {{"/api/x", HttpMethod::Get, CommandId::AudioRead},
         {"/api/x", HttpMethod::Put, CommandId::AudioWrite}}};

    EXPECT_TRUE(api::routesUnique(routes));
}

// uses-cert: stamp GOLD F9A7-2AAB-F495-1B51
TEST(RouteTable, TheAnalogCommandsArePostRoutes)
{
    constexpr std::array analog{
        CommandId::AnalogOn, CommandId::AnalogOff, CommandId::AnalogAutoOn,
        CommandId::AnalogAutoOff};

    for (const CommandId id : analog) {
        const auto row = std::ranges::find(api::kApiRouteTable, id,
                                           &ApiRoute::command);
        ASSERT_NE(row, api::kApiRouteTable.end());
        EXPECT_EQ(row->method, HttpMethod::Post);
    }
}


// uses-cert: stamp GOLD 70A9-F87A-4000-F418
TEST(RouteTable, ADeleteThatChangesStateIsAcceptedAsAWrite)
{
    constexpr std::array<ApiRoute, 2> routes{
        {{"/api/x", HttpMethod::Get, CommandId::AudioRead},
         {"/api/x", HttpMethod::Delete, CommandId::AudioWrite}}};

    EXPECT_TRUE(api::getRoutesReadOnly(routes));
    EXPECT_TRUE(api::routesUnique(routes));
}

// uses-cert: stamp GOLD 9D5B-C8B3-85F4-AF01
TEST(RouteTable, ARowThatStatesNoBodyLimitTakesTheDefault)
{
    constexpr ApiRoute route{"/api/x", HttpMethod::Post,
                             CommandId::RadioControl};

    EXPECT_EQ(route.maxBody, api::kDefaultBodyBytes);
}

// uses-cert: stamp GOLD 890D-E9F5-2145-3E1C
TEST(RouteTable, TheRowsOfTheAppKeepTheLimitTheyHad)
{
    constexpr auto app = api::joinRows(
        api::kTunerRoutes, api::kAudioRoutes, api::kStationRoutes,
        api::kDiagRoutes, api::kAnalogRoutes);

    for (const ApiRoute& route : app) {
        EXPECT_EQ(route.maxBody, api::kMaxBodyBytes) << route.path;
    }
}

namespace {

/// Path and method of one row, to compare tables with.
// uses-cert: stamp GOLD 5413-0BAA-953F-F776
struct Registration {
    /// Path served.
    std::string_view path;
    /// Method served.
    HttpMethod method;

    /// Same path and method.
    bool operator==(const Registration&) const = default;
};

/// The rows of the app, in the order the server registers them.
constexpr std::array<Registration, api::kApiRouteCount> kRegistrationOrder{{
    {api::kTunerStatusPath, HttpMethod::Get},
    {api::kTunerServicesPath, HttpMethod::Get},
    {api::kTunerTunePath, HttpMethod::Post},
    {api::kTunerPlayPath, HttpMethod::Post},
    {api::kAudioProfilePath, HttpMethod::Get},
    {api::kAudioProfilePath, HttpMethod::Put},
    {api::kStationsPath, HttpMethod::Get},
    {api::kStationsPath, HttpMethod::Post},
    {api::kStationsRemovePath, HttpMethod::Post},
    {api::kStationsReorderPath, HttpMethod::Post},
    {api::kStationsResetPath, HttpMethod::Post},
    {api::kStationsTunePath, HttpMethod::Post},
    {api::kDiagPath, HttpMethod::Get},
    {api::kAnalogOnPath, HttpMethod::Post},
    {api::kAnalogOffPath, HttpMethod::Post},
    {api::kAnalogAutoOnPath, HttpMethod::Post},
    {api::kAnalogAutoOffPath, HttpMethod::Post},
    {api::kWifiPath, HttpMethod::Post},
    {api::kWifiResetPath, HttpMethod::Post},
    {api::kSystemSafePath, HttpMethod::Post},
    {api::kSystemPowerPath, HttpMethod::Get},
    {api::kSystemPowerPath, HttpMethod::Post},
    {api::kBatteryYesPath, HttpMethod::Post},
    {api::kBatteryNoPath, HttpMethod::Post},
    {api::kSystemVersionPath, HttpMethod::Get},
    {api::kSystemBatteryPath, HttpMethod::Get},
    {api::kSystemSleepPath, HttpMethod::Get},
    {api::kSystemSleepPath, HttpMethod::Post},
    {api::kAlarmsPath, HttpMethod::Get},
    {api::kAlarmsPath, HttpMethod::Put},
    {api::kClockPath, HttpMethod::Get},
    {api::kClockPath, HttpMethod::Post},
    {api::kTunerAfPath, HttpMethod::Get},
    {api::kTunerAfPath, HttpMethod::Post},
    {api::kTunerSignalPath, HttpMethod::Get},
    {api::kTunerSpectrumPath, HttpMethod::Get},
    {api::kTunerSpectrumPath, HttpMethod::Post},
    {api::kTunerAntennaPath, HttpMethod::Post},
    {api::kStereoEnhancePath, HttpMethod::Post},
    {api::kBassEnhancePath, HttpMethod::Post},
    {api::kBeepPath, HttpMethod::Post},
    {api::kAudioResetPath, HttpMethod::Post},
    {api::kAudioLevelsPath, HttpMethod::Get},
    {api::kDspVuPath, HttpMethod::Get},
    {api::kDspParamsPath, HttpMethod::Get},
    {api::kDspParamPath, HttpMethod::Put},
    {api::kDspFeaturesPath, HttpMethod::Get},
    {api::kDspFeaturesPath, HttpMethod::Put},
    {api::kPresetsPath, HttpMethod::Get},
    {api::kPresetApplyPath, HttpMethod::Post},
    {api::kPresetSavePath, HttpMethod::Post},
    {api::kPresetDeletePath, HttpMethod::Post},
    {api::kPresetDefaultsPath, HttpMethod::Post},
    {api::kBridgeOnPath, HttpMethod::Post},
    {api::kBridgeOffPath, HttpMethod::Post},
    {api::kEspI2sPath, HttpMethod::Get},
    {api::kEspI2sOnPath, HttpMethod::Post},
    {api::kEspI2sOffPath, HttpMethod::Post},
    {api::kAudioMixerPath, HttpMethod::Get},
    {api::kAudioMixerPath, HttpMethod::Put},
    {api::kDspEepromPath, HttpMethod::Get},
    {api::kDspEepromReadPath, HttpMethod::Post},
    {api::kBtStatusPath, HttpMethod::Get},
    {api::kBtPairedPath, HttpMethod::Get},
    {api::kBtCodecPath, HttpMethod::Get},
    {api::kBtSpeakerPath, HttpMethod::Get},
    {api::kBtPairPath, HttpMethod::Post},
    {api::kBtPairStopPath, HttpMethod::Post},
    {api::kBtDisconnectPath, HttpMethod::Post},
    {api::kBtSpeakerPath, HttpMethod::Post},
    {api::kBtSpeakerPath, HttpMethod::Delete},
    {api::kBtAutoReconnectPath, HttpMethod::Post},
    {api::kBtCodecPath, HttpMethod::Post},
    {api::kTunerSlidePath, HttpMethod::Get},
    {api::kPagePath, HttpMethod::Get},
    {api::kUpdatePath, HttpMethod::Get},
    {api::kSetupPath, HttpMethod::Get},
    {api::kWifiScanPath, HttpMethod::Post},
    {api::kTunerSeekPath, HttpMethod::Post},
    {api::kTunerScanPath, HttpMethod::Post},
    {api::kTunerFullScanPath, HttpMethod::Post},
    {api::kTunerXtalMeasurePath, HttpMethod::Post},
    {api::kTunerXtalCalibratePath, HttpMethod::Post},
    {api::kBtEnablePath, HttpMethod::Post},
    {api::kBtDisablePath, HttpMethod::Post},
    {api::kBtScanPath, HttpMethod::Post},
    {api::kBtConnectPath, HttpMethod::Post},
    {api::kBtReconnectPath, HttpMethod::Post}}};

}  // namespace

// uses-cert: stamp GOLD ADB7-B620-DAEF-4E82
TEST(RouteTable, TheRowsKeepTheOrderTheyAreRegisteredIn)
{
    for (std::size_t row = 0; row < api::kApiRouteCount; ++row) {
        const ApiRoute& route = api::kApiRouteTable[row];
        EXPECT_EQ((Registration{route.path, route.method}),
                  kRegistrationOrder[row]) << route.path;
    }
}

// uses-cert: stamp GOLD 12D0-907B-D7A3-7C96
TEST(RouteTable, TheGroupTablesAddUpToTheWholeTable)
{
    const std::size_t sum = api::kTunerRoutes.size() +
                            api::kAudioRoutes.size() +
                            api::kStationRoutes.size() +
                            api::kDiagRoutes.size() +
                            api::kAnalogRoutes.size() +
                            api::kSystemRoutes.size() +
                            api::kTimerRoutes.size() +
                            api::kRadioRoutes.size() +
                            api::kDspRoutes.size() +
                            api::kDspEepromRoutes.size() +
                            api::kBluetoothRoutes.size() +
                            api::kSlideRoutes.size() +
                            api::kPageRoutes.size() +
                            api::kLongRoutes.size();

    EXPECT_EQ(sum, api::kApiRouteTable.size());
}

// uses-cert: stamp GOLD A7DE-08BF-7238-60A1
TEST(RouteTable, TheSameRowInTwoGroupsIsFoundWhenTheyAreJoined)
{
    constexpr std::array<ApiRoute, 1> first{
        {{"/api/x", HttpMethod::Get, CommandId::RadioRead}}};
    constexpr std::array<ApiRoute, 1> second{
        {{"/api/x", HttpMethod::Get, CommandId::AudioRead}}};

    constexpr auto joined = api::joinRows(first, second);

    EXPECT_EQ(joined.size(), first.size() + second.size());
    EXPECT_FALSE(api::routesUnique(joined));
}
