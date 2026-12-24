// uses-cert: stamp-file GOLD 218E-9F39-966C-53FB
/// @file
/// The route groups the image composes: what GET /api/system/version lists.
#include <gtest/gtest.h>

#include <algorithm>
#include <string_view>
#include <vector>

#include "composition/composed_routes.hpp"

// NOLINTNEXTLINE
// uses-cert: stamp GOLD 7622-713A-7608-FA60
TEST(ComposedRoutes, ListOnlyTheGroupsTheImageComposes)
{
    const api::ComposedFeatures features{composition::kComposedRouteGroups};

    const std::vector<std::string_view> expected{
        "tuner",  "stations", "audio",   "diag", "analog",
        "wifi",   "speaker",  "page",    "update", "battery",
        "mixer"};
    EXPECT_EQ(features.names(), expected);
}

/// The app takes a declared group as complete, so a group with a route
/// still not composed must stay out of the list.
// NOLINTNEXTLINE
// uses-cert: stamp GOLD C239-459F-DBED-B499
TEST(ComposedRoutes, LeaveOutTheGroupsNotWhollyComposed)
{
    const api::ComposedFeatures features{composition::kComposedRouteGroups};
    const std::vector<std::string_view> names = features.names();

    for (const std::string_view absent :
         {std::string_view{"system"}, std::string_view{"timer"}}) {
        EXPECT_EQ(std::count(names.begin(), names.end(), absent), 0)
            << absent;
    }
}
