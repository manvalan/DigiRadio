// uses-cert: stamp-file GOLD 5C53-6A04-C72E-8390
/// @file
/// The features of the route tables.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <string_view>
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

}  // namespace

// uses-cert: stamp GOLD BD5E-9EF2-EFAD-0930
TEST(RouteFeatures, EveryRowOfTheTableBelongsToOneGroup)
{
    EXPECT_TRUE(api::groupsCoverTable(api::kRouteGroups,
                                      api::kApiRouteTable));
}

// uses-cert: stamp GOLD 757D-CD8C-07FF-FBF0
TEST(RouteFeatures, AMissingGroupOrAnotherOrderIsFound)
{
    constexpr std::span<const RouteGroup> all{api::kRouteGroups};
    constexpr std::array<RouteGroup, 2> swapped{
        {{Feature::Audio, api::kAudioRoutes},
         {Feature::Tuner, api::kTunerRoutes}}};
    constexpr auto table =
        api::joinRows(api::kTunerRoutes, api::kAudioRoutes);

    EXPECT_FALSE(api::groupsCoverTable(all.first(all.size() - 1),
                                       api::kApiRouteTable));
    EXPECT_FALSE(api::groupsCoverTable(all.subspan(1),
                                       api::kApiRouteTable));
    EXPECT_FALSE(api::groupsCoverTable(swapped, table));
}

// uses-cert: stamp GOLD D01F-BF2E-4366-D2E6
TEST(RouteFeatures, AreListedOnceEachInTheOrderOfTheContract)
{
    const Names expected{"tuner",  "stations",  "audio",       "diag",
                         "analog", "wifi",      "system",      "timer",
                         "clock",  "radio_tools", "dsp",       "bluetooth",
                         "page",   "update"};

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
