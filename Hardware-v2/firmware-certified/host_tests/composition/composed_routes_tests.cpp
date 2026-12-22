// uses-cert: stamp-file GOLD 6DA4-E021-D25E-6E97
/// @file
/// The route groups the image composes: what GET /api/system/version lists.
#include <gtest/gtest.h>

#include <string_view>
#include <vector>

#include "composition/composed_routes.hpp"

// NOLINTNEXTLINE
// uses-cert: stamp GOLD C665-CEDD-8713-F93C
TEST(ComposedRoutes, ListOnlyTheGroupsTheImageComposes)
{
    const api::ComposedFeatures features{composition::kComposedRouteGroups};

    const std::vector<std::string_view> expected{
        "tuner", "audio", "diag",  "analog",
        "wifi",  "system", "page", "update"};
    EXPECT_EQ(features.names(), expected);
}
