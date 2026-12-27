// uses-cert: stamp-file GOLD 09BE-E2A9-E898-9688
/// @file
/// The route groups the image composes: what GET /api/system/version lists.
#include <gtest/gtest.h>

#include <algorithm>
#include <string_view>
#include <vector>

#include "composition/composed_routes.hpp"

// NOLINTNEXTLINE
// uses-cert: stamp GOLD 2575-4ACC-F247-965A
TEST(ComposedRoutes, ListOnlyTheGroupsTheImageComposes)
{
    const api::ComposedFeatures features{composition::kComposedRouteGroups};

    const std::vector<std::string_view> expected{
        "tuner",  "stations", "audio",  "diag",   "analog", "wifi",
        "timer",  "clock",    "speaker", "page",  "update", "battery",
        "electrical", "mixer", "mixer_scenes", "eq", "outputs", "fs"};
    EXPECT_EQ(features.names(), expected);
}

/// The app takes a declared group as complete, so a group with a route
/// still not composed must stay out of the list.
// NOLINTNEXTLINE
// uses-cert: stamp GOLD 788D-6ABE-4422-085D
TEST(ComposedRoutes, LeaveOutTheGroupsNotWhollyComposed)
{
    const api::ComposedFeatures features{composition::kComposedRouteGroups};
    const std::vector<std::string_view> names = features.names();

    for (const std::string_view absent :
         {std::string_view{"system"}, std::string_view{"alarms"}}) {
        EXPECT_EQ(std::count(names.begin(), names.end(), absent), 0)
            << absent;
    }
}
