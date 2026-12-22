// uses-cert: stamp-file GOLD 2024-CE1B-7E59-4E4F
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

// uses-cert: stamp GOLD AA64-9275-894F-0B16
TEST(RouteFeatures, AreListedOnceEachInTheOrderOfTheContract)
{
    const Names expected{"tuner",  "stations",  "audio",       "diag",
                         "analog", "wifi",      "system",      "timer",
                         "clock",  "radio_tools", "dsp",       "bluetooth",
                         "page",   "update"};

    EXPECT_EQ(api::featuresOf(api::kRouteGroups), expected);
}

// uses-cert: stamp GOLD 1AAB-EFE9-6223-3FDB
TEST(RouteFeatures, AGroupThatIsNotServedIsNotListed)
{
    constexpr auto served = std::to_array<RouteGroup>(
        {{Feature::Dsp, api::kDspRoutes},
         {Feature::Tuner, api::kTunerRoutes},
         {Feature::Dsp, api::kDspEepromRoutes}});

    EXPECT_EQ(api::featuresOf(served), (Names{"tuner", "dsp"}));
}

// uses-cert: stamp GOLD 6522-8953-2447-8083
TEST(RouteFeatures, UpdateIsListedOnlyWithItsPage)
{
    constexpr auto served = std::to_array<RouteGroup>(
        {{Feature::Page, api::kRootPageRoutes}});

    EXPECT_EQ(api::featuresOf(served), (Names{"page"}));
}

// uses-cert: stamp GOLD 4B5C-3B98-33E6-E970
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
    EXPECT_EQ(api::featuresOf(served), (Names{"wifi"}));
}
