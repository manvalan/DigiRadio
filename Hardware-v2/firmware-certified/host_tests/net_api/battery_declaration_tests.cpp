// uses-cert: stamp-file GOLD F511-BF6A-FC62-1A88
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
// uses-cert: stamp GOLD 2CA3-FCD1-1D83-6CFE
struct Rig {
    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    commands::CommandDispatcher dispatcher;
    power_test::FakeBatteryFitment store;
    api_test::FakeCommandGate gate;
    api::BatteryDeclaration declaration{
        {dispatcher, store, charger, gate}};

    /// Runs the start of the charger.
    // uses-cert: stamp GOLD 570B-74BA-6A42-5DF8
    void start()
    {
        (void)charger.configureSafeCharge(
            *power::ChargeLimit::make(power::kMaxCharge));
    }
};

// uses-cert: stamp GOLD 9F91-A47F-C556-89B5
boot::HttpResponse post(boot::IEndpoint& endpoint)
{
    return endpoint.handle(requestOf(HttpMethod::Post));
}

}  // namespace

// uses-cert: stamp GOLD 5D09-A393-BD45-46FE
TEST(BatteryDeclaration, AcceptsABatteryOnAnIdentifiedCharger)
{
    Rig rig;
    rig.start();

    const auto response = post(rig.declaration.yes());

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.store.value, BatteryFitted::Yes);
}

// uses-cert: stamp GOLD 8BEB-E659-B878-49C2
TEST(BatteryDeclaration, RefusesABatteryBeforeTheStart)
{
    Rig rig;

    const auto response = post(rig.declaration.yes());

    EXPECT_NE(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.store.writes, 0);
}

// uses-cert: stamp GOLD 9EC5-1F3B-18B7-AD8E
TEST(BatteryDeclaration, RefusesABatteryOnAnotherPart)
{
    Rig rig;
    rig.bus.setByte(power::kRegPartInfo, power_test::kLowPartByte);
    rig.start();

    const auto response = post(rig.declaration.yes());

    EXPECT_NE(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.store.writes, 0);
}

// uses-cert: stamp GOLD F702-E1F8-8C45-394A
TEST(BatteryDeclaration, AlwaysAcceptsNoBattery)
{
    Rig rig;
    rig.store.value = BatteryFitted::Yes;

    const auto response = post(rig.declaration.no());

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.store.value, BatteryFitted::No);
}
