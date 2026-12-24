// uses-cert: stamp-file GOLD CAE9-778D-8807-9807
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

// uses-cert: stamp GOLD 59F7-442F-EC10-CF5C
bool same(const LegacyRoute& left, const LegacyRoute& right)
{
    return left.method == right.method && left.path == right.path;
}

// uses-cert: stamp GOLD E367-957E-A535-1F51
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

// uses-cert: stamp GOLD FECE-8F34-E816-3886
bool leftOut(const LegacyRoute& route)
{
    return std::ranges::any_of(
        api_test::kLeftOutRoutes, [&route](const LeftOutRoute& row) {
            return same(route, row.route);
        });
}

// uses-cert: stamp GOLD 80D0-283C-A94D-AB08
std::string nameOf(const LegacyRoute& route)
{
    return std::to_string(static_cast<int>(route.method)) + " " +
           std::string(route.path);
}

// uses-cert: stamp GOLD 0990-DF22-4651-1B2F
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

// uses-cert: stamp GOLD 5424-3AF5-9BDE-96C3
TEST(RouteInventory, EveryRowIsServedOrNamedAsLeftOut)
{
    for (const LegacyRoute& route : api_test::kLegacyRoutes) {
        EXPECT_NE(served(route), leftOut(route)) << nameOf(route);
    }
}

// uses-cert: stamp GOLD 811F-12D6-CCF2-9A58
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

// uses-cert: stamp GOLD 6A82-2628-BC50-5AB1
TEST(RouteInventory, TheRoutesOfTheV2AloneAreServed)
{
    for (const LegacyRoute& route : api_test::kVersionTwoRoutes) {
        EXPECT_TRUE(served(route)) << nameOf(route);
    }
}
