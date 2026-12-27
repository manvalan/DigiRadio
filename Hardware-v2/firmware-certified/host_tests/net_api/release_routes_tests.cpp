// uses-cert: stamp-file GOLD 998D-9559-F39C-865E
/// @file
/// The release composes no route of the trial image.

#include <algorithm>
#include <string_view>

#include <gtest/gtest.h>

#include "api/route_features.hpp"
#include "api/route_table.hpp"

namespace {

/// Start of every path of the trial image.
constexpr std::string_view kTrialPrefix = "/api/trial/";

/// True for a path of the trial image.
// uses-cert: stamp GOLD B8CC-49F0-E1FA-59E6
bool isTrialPath(const api::ApiRoute& route)
{
    return std::string_view(route.path).starts_with(kTrialPrefix);
}

}  // namespace

/// No row of the table of the release is a route of the trial image.
// uses-cert: stamp GOLD 6856-4A71-0327-C981
TEST(ReleaseRoutes, TableHasNoTrialRoute)
{
    EXPECT_TRUE(std::ranges::none_of(api::kApiRouteTable, isTrialPath));
}

/// No group of features of the release holds a route of the trial image.
// uses-cert: stamp GOLD 189F-2234-4A24-F7DC
TEST(ReleaseRoutes, GroupsHaveNoTrialRoute)
{
    for (const api::RouteGroup& group : api::kRouteGroups) {
        EXPECT_TRUE(std::ranges::none_of(group.routes, isTrialPath));
    }
}
