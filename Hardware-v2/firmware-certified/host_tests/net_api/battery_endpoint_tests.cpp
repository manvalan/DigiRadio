// uses-cert: stamp-file GOLD 1490-CDF4-23F5-18A8
/// @file
/// POST /api/battery/fitted/yes and no.

#include <gtest/gtest.h>

#include "api/battery_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_battery_fitment.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using power::BatteryFitted;

/// The two endpoints over their fakes.
// uses-cert: stamp GOLD DDAB-BC8E-9EE9-3C6B
struct Rig {
    commands::CommandDispatcher dispatcher;
    power_test::FakeBatteryFitment fitment;
    api_test::FakeCommandGate gate;
    api::BatteryPorts ports{dispatcher, fitment, gate};
    api::BatteryFittedEndpoint yes{ports, BatteryFitted::Yes};
    api::BatteryFittedEndpoint no{ports, BatteryFitted::No};
};

// uses-cert: stamp GOLD 37DE-6A55-768A-ECCC
boot::HttpResponse post(boot::IEndpoint& endpoint)
{
    return endpoint.handle(requestOf(HttpMethod::Post));
}

}  // namespace

// uses-cert: stamp GOLD B5E1-0E68-B4FA-B114
TEST(BatteryFittedEndpoint, YesStoresTheDeclarationOverHttp)
{
    Rig rig;

    const auto response = post(rig.yes);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"yes"})");
    EXPECT_EQ(rig.fitment.value, BatteryFitted::Yes);
    EXPECT_EQ(rig.fitment.source, platform::CommandSource::Http);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::BatteryFittedSet);
}

// uses-cert: stamp GOLD 056C-0338-AB13-218D
TEST(BatteryFittedEndpoint, NoStoresTheDeclaration)
{
    Rig rig;
    rig.fitment.value = BatteryFitted::Yes;

    const auto response = post(rig.no);

    EXPECT_EQ(response.body, R"({"status":"no"})");
    EXPECT_EQ(rig.fitment.value, BatteryFitted::No);
}

// uses-cert: stamp GOLD 1587-1B04-823F-B641
TEST(BatteryFittedEndpoint, ARefusedCommandAndAGetStoreNothing)
{
    Rig rig;
    api_test::expectNotServed(rig.yes, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(post(rig.yes));

    EXPECT_EQ(rig.fitment.writes, 0);
}
