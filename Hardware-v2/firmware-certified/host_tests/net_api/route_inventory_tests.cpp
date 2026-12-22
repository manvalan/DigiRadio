// uses-cert: stamp-file GOLD 4831-3CB0-75A8-EB44
/// @file
/// Inventory of the legacy contract: each route is served by a route table
/// or the boot server, or is named as left out with its reason.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <string>

#include "api/route_table.hpp"
#include "boot/http_constants.hpp"
#include "route_inventory.hpp"

namespace {

using api_test::LeftOutRoute;
using api_test::LegacyRoute;
using boot::HttpMethod;

/// The routes the boot server registers by itself.
constexpr std::array<LegacyRoute, api_test::kBootServerRouteCount>
    kBootServerRoutes{{
        {HttpMethod::Get, boot::kHealthPath},
        {HttpMethod::Post, boot::kOtaPath},
        {HttpMethod::Post, boot::kRecoveryPath},
    }};

// uses-cert: stamp GOLD D619-A5B6-29A1-A7F0
bool same(const LegacyRoute& left, const LegacyRoute& right)
{
    return left.method == right.method && left.path == right.path;
}

// uses-cert: stamp GOLD 715A-A302-CE3A-4D32
bool served(const LegacyRoute& route)
{
    const bool byTable = std::ranges::any_of(
        api::kApiRouteTable, [&route](const api::ApiRoute& row) {
            return same(route, {row.method, row.path});
        });
    return byTable || std::ranges::any_of(
                          kBootServerRoutes, [&route](const auto& row) {
                              return same(route, row);
                          });
}

// uses-cert: stamp GOLD F9D8-89DF-4BAC-CCD7
bool leftOut(const LegacyRoute& route)
{
    return std::ranges::any_of(
        api_test::kLeftOutRoutes, [&route](const LeftOutRoute& row) {
            return same(route, row.route);
        });
}

// uses-cert: stamp GOLD D71B-1428-ED9B-1ED1
std::string nameOf(const LegacyRoute& route)
{
    return std::to_string(static_cast<int>(route.method)) + " " +
           std::string(route.path);
}

// uses-cert: stamp GOLD F605-73F2-599C-6526
TEST(RouteInventory, HasEveryRowOfThePlanOnce)
{
    EXPECT_EQ(api_test::kLegacyRoutes.size(), api_test::kLegacyRouteCount);
    for (const LegacyRoute& route : api_test::kLegacyRoutes) {
        const auto copies = std::ranges::count_if(
            api_test::kLegacyRoutes, [&route](const LegacyRoute& other) {
                return same(route, other);
            });
        EXPECT_EQ(copies, 1) << nameOf(route);
    }
}

// uses-cert: stamp GOLD 7156-ED5C-F358-A6A3
TEST(RouteInventory, EveryRowIsServedOrNamedAsLeftOut)
{
    for (const LegacyRoute& route : api_test::kLegacyRoutes) {
        EXPECT_NE(served(route), leftOut(route)) << nameOf(route);
    }
}

// uses-cert: stamp GOLD C328-7BC9-3967-3C65
TEST(RouteInventory, TheLeftOutRowsAreRowsOfThePlan)
{
    for (const LeftOutRoute& row : api_test::kLeftOutRoutes) {
        EXPECT_TRUE(std::ranges::any_of(
            api_test::kLegacyRoutes, [&row](const LegacyRoute& route) {
                return same(route, row.route);
            }))
            << nameOf(row.route);
    }
}

}  // namespace

// uses-cert: stamp GOLD 6C9F-2D57-730B-5C0D
TEST(RouteInventory, TheRoutesOfTheV2AloneAreServed)
{
    for (const LegacyRoute& route : api_test::kVersionTwoRoutes) {
        EXPECT_TRUE(served(route)) << nameOf(route);
    }
}
