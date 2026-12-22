// uses-cert: stamp-file GOLD 6AA9-1177-D9CD-F4AA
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
// uses-cert: stamp GOLD 3E86-BD3F-6EDC-7427
struct Rig {
    commands::CommandDispatcher dispatcher;
    power_test::FakeBatteryFitment fitment;
    api_test::FakeCommandGate gate;
    api::BatteryPorts ports{dispatcher, fitment, gate};
    api::BatteryFittedEndpoint yes{ports, BatteryFitted::Yes};
    api::BatteryFittedEndpoint no{ports, BatteryFitted::No};
};

// uses-cert: stamp GOLD 0403-129F-FA3C-564D
boot::HttpResponse post(boot::IEndpoint& endpoint)
{
    return endpoint.handle(requestOf(HttpMethod::Post));
}

}  // namespace

// uses-cert: stamp GOLD F246-60DC-617A-9F1A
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

// uses-cert: stamp GOLD 3E3F-EC19-3604-5660
TEST(BatteryFittedEndpoint, NoStoresTheDeclaration)
{
    Rig rig;
    rig.fitment.value = BatteryFitted::Yes;

    const auto response = post(rig.no);

    EXPECT_EQ(response.body, R"({"status":"no"})");
    EXPECT_EQ(rig.fitment.value, BatteryFitted::No);
}

// uses-cert: stamp GOLD 7466-ECA6-CD10-8125
TEST(BatteryFittedEndpoint, ARefusedCommandAndAGetStoreNothing)
{
    Rig rig;
    api_test::expectNotServed(rig.yes, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(post(rig.yes));

    EXPECT_EQ(rig.fitment.writes, 0);
}
