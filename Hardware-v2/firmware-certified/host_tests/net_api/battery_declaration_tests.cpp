// uses-cert: stamp-file GOLD 481C-0849-CBFB-6277
/// @file
/// The declaration routes as the image composes them: behind the identity of
/// the charger.

#include <gtest/gtest.h>

#include "api/battery_declaration.hpp"
#include "endpoint_test_support.hpp"
#include "fake_battery_fitment.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using power::BatteryFitted;

/// The composed routes over a fake store and a charger on a fake bus.
// uses-cert: stamp GOLD 6BCD-BC77-B7D4-D45B
struct Rig {
    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    commands::CommandDispatcher dispatcher;
    power_test::FakeBatteryFitment store;
    api_test::FakeCommandGate gate;
    api::BatteryDeclaration declaration{
        {dispatcher, store, charger, gate}};

    /// Runs the start of the charger.
    // uses-cert: stamp GOLD 3622-812F-4782-4407
    void start()
    {
        (void)charger.configureSafeCharge(
            *power::ChargeLimit::make(power::kMaxCharge));
    }
};

// uses-cert: stamp GOLD 7669-A84A-6D69-FF3A
boot::HttpResponse post(boot::IEndpoint& endpoint)
{
    return endpoint.handle(requestOf(HttpMethod::Post));
}

}  // namespace

// uses-cert: stamp GOLD C537-E112-CF91-63C7
TEST(BatteryDeclaration, AcceptsABatteryOnAnIdentifiedCharger)
{
    Rig rig;
    rig.start();

    const auto response = post(rig.declaration.yes());

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.store.value, BatteryFitted::Yes);
}

// uses-cert: stamp GOLD EE99-596E-B062-D213
TEST(BatteryDeclaration, RefusesABatteryBeforeTheStart)
{
    Rig rig;

    const auto response = post(rig.declaration.yes());

    EXPECT_NE(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.store.writes, 0);
}

// uses-cert: stamp GOLD 836E-BDE2-188B-DAD3
TEST(BatteryDeclaration, RefusesABatteryOnAnotherPart)
{
    Rig rig;
    rig.bus.setByte(power::kRegPartInfo, power_test::kLowPartByte);
    rig.start();

    const auto response = post(rig.declaration.yes());

    EXPECT_NE(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.store.writes, 0);
}

// uses-cert: stamp GOLD 4FD0-103E-6363-EE64
TEST(BatteryDeclaration, AlwaysAcceptsNoBattery)
{
    Rig rig;
    rig.store.value = BatteryFitted::Yes;

    const auto response = post(rig.declaration.no());

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.store.value, BatteryFitted::No);
}
