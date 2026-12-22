// uses-cert: stamp-file GOLD 0740-C2B1-D69F-74A1
/// @file
/// The checks of the route table, on tables that break them.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>

#include "api/route_table.hpp"

namespace {

using api::ApiRoute;
using boot::HttpMethod;
using commands::CommandId;

}  // namespace

// uses-cert: stamp GOLD 2426-2550-95AF-F47A
TEST(RouteTable, AGetThatChangesStateIsFound)
{
    constexpr std::array<ApiRoute, 1> routes{
        {{"/api/x", HttpMethod::Get, CommandId::RadioControl}}};

    EXPECT_FALSE(api::getRoutesReadOnly(routes));
}

// uses-cert: stamp GOLD 1138-CC6F-4BEC-95EE
TEST(RouteTable, APostThatChangesStateIsAccepted)
{
    constexpr std::array<ApiRoute, 1> routes{
        {{"/api/x", HttpMethod::Post, CommandId::RadioControl}}};

    EXPECT_TRUE(api::getRoutesReadOnly(routes));
}

// uses-cert: stamp GOLD A1D0-208C-3A3E-1860
TEST(RouteTable, AGetWithAnUnknownCommandIsFound)
{
    const std::array<ApiRoute, 1> routes{
        {{"/api/x", HttpMethod::Get,
          static_cast<CommandId>(commands::kCommandCount)}}};

    EXPECT_FALSE(api::getRoutesReadOnly(routes));
    EXPECT_FALSE(api::routesAllowedOverHttp(routes));
}

// uses-cert: stamp GOLD AAE5-2B50-2FFA-4F1C
TEST(RouteTable, TheSamePathAndMethodTwiceIsFound)
{
    constexpr std::array<ApiRoute, 2> routes{
        {{"/api/x", HttpMethod::Get, CommandId::RadioRead},
         {"/api/x", HttpMethod::Get, CommandId::AudioRead}}};

    EXPECT_FALSE(api::routesUnique(routes));
}

// uses-cert: stamp GOLD 8BDD-F24D-B689-E7B2
TEST(RouteTable, TheSamePathWithTwoMethodsIsAccepted)
{
    constexpr std::array<ApiRoute, 2> routes{
        {{"/api/x", HttpMethod::Get, CommandId::AudioRead},
         {"/api/x", HttpMethod::Put, CommandId::AudioWrite}}};

    EXPECT_TRUE(api::routesUnique(routes));
}

// uses-cert: stamp GOLD F9A7-2AAB-F495-1B51
TEST(RouteTable, TheAnalogCommandsArePostRoutes)
{
    constexpr std::array analog{
        CommandId::AnalogOn, CommandId::AnalogOff, CommandId::AnalogAutoOn,
        CommandId::AnalogAutoOff};

    for (const CommandId id : analog) {
        const auto row = std::ranges::find(api::kApiRouteTable, id,
                                           &ApiRoute::command);
        ASSERT_NE(row, api::kApiRouteTable.end());
        EXPECT_EQ(row->method, HttpMethod::Post);
    }
}


// uses-cert: stamp GOLD 70A9-F87A-4000-F418
TEST(RouteTable, ADeleteThatChangesStateIsAcceptedAsAWrite)
{
    constexpr std::array<ApiRoute, 2> routes{
        {{"/api/x", HttpMethod::Get, CommandId::AudioRead},
         {"/api/x", HttpMethod::Delete, CommandId::AudioWrite}}};

    EXPECT_TRUE(api::getRoutesReadOnly(routes));
    EXPECT_TRUE(api::routesUnique(routes));
}

// uses-cert: stamp GOLD 9D5B-C8B3-85F4-AF01
TEST(RouteTable, ARowThatStatesNoBodyLimitTakesTheDefault)
{
    constexpr ApiRoute route{"/api/x", HttpMethod::Post,
                             CommandId::RadioControl};

    EXPECT_EQ(route.maxBody, api::kDefaultBodyBytes);
}

// uses-cert: stamp GOLD 1891-32E0-7F50-533C
TEST(RouteTable, TheRowsOfTheAppKeepTheLimitTheyHad)
{
    for (const ApiRoute& route : api::kApiRouteTable) {
        EXPECT_EQ(route.maxBody, api::kMaxBodyBytes) << route.path;
    }
}
