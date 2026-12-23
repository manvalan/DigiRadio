// uses-cert: stamp-file GOLD 8642-EFD0-76DE-AAB6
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
// uses-cert: stamp GOLD 1143-ADA8-72A1-5B58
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

/// The feature of every group that has this route.
// uses-cert: stamp GOLD C89B-9F52-297E-54BD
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

// uses-cert: stamp GOLD BD5E-9EF2-EFAD-0930
TEST(RouteFeatures, EveryRowOfTheTableBelongsToOneGroup)
{
    EXPECT_TRUE(api::groupsCoverTable(api::kRouteGroups,
                                      api::kApiRouteTable));
}

// uses-cert: stamp GOLD FA0C-C6DB-6E15-CDA3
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

// uses-cert: stamp GOLD D27B-416A-E277-E63D
TEST(RouteFeatures, AreListedOnceEachInTheOrderOfTheContract)
{
    const Names expected{"tuner",  "stations",  "audio",       "diag",
                         "analog", "wifi",      "system",      "timer",
                         "clock",  "radio_tools", "dsp",       "bluetooth",
                         "speaker", "page", "update", "battery"};

    EXPECT_EQ(featuresOf(api::kRouteGroups), expected);
}

// uses-cert: stamp GOLD AC61-7D6E-7E7F-B418
TEST(RouteFeatures, AGroupThatIsNotServedIsNotListed)
{
    constexpr auto served = std::to_array<RouteGroup>(
        {{Feature::Dsp, api::kDspRoutes},
         {Feature::Tuner, api::kTunerRoutes},
         {Feature::Dsp, api::kDspEepromRoutes}});

    EXPECT_EQ(featuresOf(served), (Names{"tuner", "dsp"}));
}

// uses-cert: stamp GOLD 5F3F-0EDC-6678-8F3B
TEST(RouteFeatures, UpdateIsListedOnlyWithItsPage)
{
    constexpr auto served = std::to_array<RouteGroup>(
        {{Feature::Page, api::kRootPageRoutes}});

    EXPECT_EQ(featuresOf(served), (Names{"page"}));
}

// uses-cert: stamp GOLD 13B1-A8CB-2858-88CB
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

// uses-cert: stamp GOLD 1444-5DBB-8D86-DCFA
TEST(ComposedFeatures, NothingRegisteredListsNothing)
{
    EXPECT_EQ(api::ComposedFeatures{}.names(), Names{});
}

// uses-cert: stamp GOLD C9D8-E142-EB9F-D7B9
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

// uses-cert: stamp GOLD E095-A44A-5CE4-E2E0
TEST(ComposedFeatures, AGroupWithoutRowsAddsNothing)
{
    constexpr auto empty =
        std::to_array<RouteGroup>({{Feature::Bluetooth, {}}});

    EXPECT_EQ(api::ComposedFeatures{empty}.names(), Names{});
}

// uses-cert: stamp GOLD E138-4E92-2D92-F85F
TEST(RouteFeatures, TheRoutesOfTheSpeakerContractBelongToSpeakerAlone)
{
    EXPECT_EQ(api::kSpeakerRoutes.size(), kContract.size());
    for (const auto& [method, path] : kContract) {
        EXPECT_EQ(featuresServing(method, path),
                  (std::vector{Feature::Speaker}))
            << path;
    }
}

// uses-cert: stamp GOLD 2E2A-B6DB-738E-0E44
TEST(RouteFeatures, TheSpeakerRoutesAreListedAsSpeaker)
{
    constexpr auto served = std::to_array<RouteGroup>(
        {{Feature::Speaker, api::kSpeakerRoutes}});

    EXPECT_EQ(featuresOf(served), (Names{"speaker"}));
}
