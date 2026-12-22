// uses-cert: stamp-file GOLD CCE0-6544-F917-B43C
/// @file
/// The features of the route tables.
#include <gtest/gtest.h>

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

// uses-cert: stamp GOLD DC87-E1CC-72CB-BC63
TEST(RouteFeatures, AreListedOnceEachInTheOrderOfTheContract)
{
    const Names expected{"tuner",  "stations",  "audio",       "diag",
                         "analog", "wifi",      "system",      "timer",
                         "clock",  "radio_tools", "dsp",       "bluetooth",
                         "page"};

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
