// uses-cert: stamp-file GOLD F49E-C210-B385-4D71
/// @file
/// The features of the route tables.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <string_view>
#include <utility>
#include <vector>

#include "api/route_features.hpp"

namespace {

using api::Feature;
using api::RouteGroup;

using Names = std::vector<std::string_view>;

/// The names a composition of just these groups would answer.
// uses-cert: stamp GOLD E923-EA97-EBF5-33CF
Names featuresOf(std::span<const RouteGroup> groups)
{
    return api::ComposedFeatures{groups}.names();
}

/// The routes of the contract of the speaker screen.
constexpr auto kContract =
    std::to_array<std::pair<boot::HttpMethod, std::string_view>>(
        {{boot::HttpMethod::Get, "/api/bluetooth/status"},
         {boot::HttpMethod::Get, "/api/bluetooth/speaker"},
         {boot::HttpMethod::Post, "/api/bluetooth/scan"},
         {boot::HttpMethod::Post, "/api/bluetooth/connect"},
         {boot::HttpMethod::Post, "/api/bluetooth/reconnect"},
         {boot::HttpMethod::Post, "/api/bluetooth/disconnect"},
         {boot::HttpMethod::Delete, "/api/bluetooth/speaker"}});

/// The routes of the calibration guided by the app (Architetto 28/12, F3):
/// the antenna curve, the crystal job and xtal-calibrate.
constexpr auto kCalibration =
    std::to_array<std::pair<boot::HttpMethod, std::string_view>>(
        {{boot::HttpMethod::Get, "/api/tuner/antenna-curve"},
         {boot::HttpMethod::Post, "/api/tuner/antenna-curve"},
         {boot::HttpMethod::Post, "/api/tuner/antenna-curve/cancel"},
         {boot::HttpMethod::Post, "/api/tuner/antenna-curve/apply"},
         {boot::HttpMethod::Post, "/api/tuner/antenna-curve/factory"},
         {boot::HttpMethod::Get, "/api/tuner/xtal-job"},
         {boot::HttpMethod::Post, "/api/tuner/xtal-job"},
         {boot::HttpMethod::Post, "/api/tuner/xtal-job/cancel"},
         {boot::HttpMethod::Post, "/api/tuner/xtal-job/factory"},
         {boot::HttpMethod::Post, "/api/tuner/xtal-calibrate"}});

/// The feature of every group that has this route.
// uses-cert: stamp GOLD C32A-35FD-9635-3EAE
std::vector<Feature> featuresServing(boot::HttpMethod method,
                                     std::string_view path)
{
    std::vector<Feature> features;
    for (const RouteGroup& group : api::kRouteGroups) {
        for (const api::ApiRoute& route : group.routes) {
            if (route.method == method && path == route.path) {
                features.push_back(group.feature);
            }
        }
    }
    return features;
}

}  // namespace

// uses-cert: stamp GOLD 81F0-1314-49A4-76A3
TEST(RouteFeatures, EveryRowOfTheTableBelongsToOneGroup)
{
    EXPECT_TRUE(api::groupsCoverTable(api::kRouteGroups,
                                      api::kApiRouteTable));
}

// uses-cert: stamp GOLD F961-3A64-F895-2704
TEST(RouteFeatures, AMissingARepeatedOrAForeignRowIsFound)
{
    constexpr std::span<const RouteGroup> all{api::kRouteGroups};
    constexpr auto twice = std::to_array<RouteGroup>(
        {{Feature::Tuner, api::kTunerRoutes},
         {Feature::Audio, api::kTunerRoutes}});
    constexpr auto foreign = std::to_array<RouteGroup>(
        {{Feature::Audio, api::kAudioRoutes}});
    constexpr auto table =
        api::joinRows(api::kTunerRoutes, api::kAudioRoutes);
    constexpr auto pair = api::joinRows(api::kAudioRoutes);

    EXPECT_FALSE(api::groupsCoverTable(all.first(all.size() - 1),
                                       api::kApiRouteTable));
    EXPECT_FALSE(api::groupsCoverTable(all.subspan(1),
                                       api::kApiRouteTable));
    EXPECT_FALSE(api::groupsCoverTable(twice, table));
    EXPECT_TRUE(api::groupsCoverTable(foreign, pair));
    EXPECT_FALSE(api::groupsCoverTable(foreign, api::kClockRoutes));
}

// uses-cert: stamp GOLD 84FA-BDC0-9EEC-1609
TEST(RouteFeatures, AreListedOnceEachInTheOrderOfTheContract)
{
    const Names expected{"tuner",  "stations",  "audio",       "diag",
                         "analog", "wifi",      "system",      "timer",
                         "clock",  "radio_tools", "dsp",       "bluetooth",
                         "speaker", "page", "update", "battery",
                         "alarms", "electrical", "mixer",
                         "mixer_scenes", "eq", "outputs", "fs",
                         "calibration"};

    EXPECT_EQ(featuresOf(api::kRouteGroups), expected);
}

// uses-cert: stamp GOLD 3AAD-982B-A3D2-B919
TEST(RouteFeatures, AGroupThatIsNotServedIsNotListed)
{
    constexpr auto served = std::to_array<RouteGroup>(
        {{Feature::Dsp, api::kDspRoutes},
         {Feature::Tuner, api::kTunerRoutes},
         {Feature::Dsp, api::kDspEepromRoutes}});

    EXPECT_EQ(featuresOf(served), (Names{"tuner", "dsp"}));
}

// uses-cert: stamp GOLD 479E-2479-5E19-129F
TEST(RouteFeatures, UpdateIsListedOnlyWithItsPage)
{
    constexpr auto served = std::to_array<RouteGroup>(
        {{Feature::Page, api::kRootPageRoutes}});

    EXPECT_EQ(featuresOf(served), (Names{"page"}));
}

// uses-cert: stamp GOLD 886C-1E71-D39C-D8AA
TEST(RouteFeatures, TheSetupPageBelongsToWifi)
{
    constexpr auto served = std::to_array<RouteGroup>(
        {{Feature::Wifi, api::kSetupPageRoutes}});
    const auto ofSetup = [](const RouteGroup& group) {
        return group.routes.size() == 1 &&
               std::string_view(group.routes.front().path) ==
                   api::kSetupPath;
    };
    const auto* found = std::ranges::find_if(api::kRouteGroups, ofSetup);

    ASSERT_NE(found, api::kRouteGroups.end());
    EXPECT_EQ(found->feature, Feature::Wifi);
    EXPECT_EQ(featuresOf(served), (Names{"wifi"}));
}

// uses-cert: stamp GOLD E241-356A-6D6D-99A8
TEST(ComposedFeatures, NothingRegisteredListsNothing)
{
    EXPECT_EQ(api::ComposedFeatures{}.names(), Names{});
}

// uses-cert: stamp GOLD A617-2B30-B08B-CE9F
TEST(ComposedFeatures, GrowsWithEachRegistrationInTheOrderOfTheContract)
{
    constexpr auto dsp = std::to_array<RouteGroup>(
        {{Feature::Dsp, api::kDspRoutes}});
    constexpr auto tuner = std::to_array<RouteGroup>(
        {{Feature::Tuner, api::kTunerRoutes}});
    api::ComposedFeatures composed;

    composed.add(dsp);
    composed.add(tuner);
    composed.add(dsp);

    EXPECT_EQ(composed.names(), (Names{"tuner", "dsp"}));
}

// uses-cert: stamp GOLD 184D-ED5E-8B63-C0AA
TEST(ComposedFeatures, AGroupWithoutRowsAddsNothing)
{
    constexpr auto empty =
        std::to_array<RouteGroup>({{Feature::Bluetooth, {}}});

    EXPECT_EQ(api::ComposedFeatures{empty}.names(), Names{});
}

// uses-cert: stamp GOLD 6C18-EDAE-1547-E68B
TEST(RouteFeatures, TheRoutesOfTheSpeakerContractBelongToSpeakerAlone)
{
    EXPECT_EQ(api::kSpeakerRoutes.size(), kContract.size());
    for (const auto& [method, path] : kContract) {
        EXPECT_EQ(featuresServing(method, path),
                  (std::vector{Feature::Speaker}))
            << path;
    }
}

// uses-cert: stamp GOLD 729A-2A82-C727-B08C
TEST(RouteFeatures, TheSpeakerRoutesAreListedAsSpeaker)
{
    constexpr auto served = std::to_array<RouteGroup>(
        {{Feature::Speaker, api::kSpeakerRoutes}});

    EXPECT_EQ(featuresOf(served), (Names{"speaker"}));
}

// uses-cert: stamp GOLD 3E1E-204E-A0EA-7A87
TEST(RouteFeatures, TheMixerRoutesBelongToMixerAlone)
{
    for (const auto method :
         {boot::HttpMethod::Get, boot::HttpMethod::Put}) {
        EXPECT_EQ(featuresServing(method, "/api/audio/mixer"),
                  (std::vector{Feature::Mixer}));
    }
}

// uses-cert: stamp GOLD 778E-A005-74AC-EB04
TEST(RouteFeatures, NoOtherRouteIsListedAsMixer)
{
    for (const RouteGroup& group : api::kRouteGroups) {
        for (const api::ApiRoute& route : group.routes) {
            EXPECT_EQ(group.feature == Feature::Mixer,
                      std::string_view(route.path) == "/api/audio/mixer")
                << route.path;
        }
    }
}

// uses-cert: stamp GOLD 8D07-C6F4-FB4E-0888
TEST(RouteFeatures, TheCalibrationRoutesBelongToCalibrationAlone)
{
    EXPECT_EQ(api::kCalibrationRoutes.size(), kCalibration.size());
    for (const auto& [method, path] : kCalibration) {
        EXPECT_EQ(featuresServing(method, path),
                  (std::vector{Feature::Calibration}))
            << path;
    }
}

/// xtal-measure, which the crystal job replaces, stays a tuner route.
// uses-cert: stamp GOLD C870-1597-3084-73D1
TEST(RouteFeatures, NoOtherRouteIsListedAsCalibration)
{
    std::size_t rows = 0;
    for (const RouteGroup& group : api::kRouteGroups) {
        rows += group.feature == Feature::Calibration ? group.routes.size()
                                                      : 0;
    }
    EXPECT_EQ(rows, kCalibration.size());
    EXPECT_EQ(featuresServing(boot::HttpMethod::Post,
                              "/api/tuner/xtal-measure"),
              (std::vector{Feature::Tuner}));
}
