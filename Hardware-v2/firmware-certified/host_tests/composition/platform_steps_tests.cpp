// uses-cert: stamp-file GOLD 2E5C-532A-9F29-990E
/// @file
/// Host tests of the platform steps of the start.

#include <algorithm>

#include <gtest/gtest.h>

#include "composition/late_i2c_bus.hpp"
#include "composition/platform_steps.hpp"
#include "diag/diag_registry.hpp"
#include "diag_fakes.hpp"
#include "diag_test_constants.hpp"
#include "fake_eeprom_bus.hpp"
#include "fake_spi_nor.hpp"
#include "gate_rig.hpp"
#include "power/bq25896_registers.hpp"
#include "storage/eeprom24_constants.hpp"
#include "storage_test_constants.hpp"

namespace {

/// The image the identity starts with.
// uses-cert: stamp GOLD 21B6-CEA4-289F-63CA
boot::ImageIdentity testImage()
{
    return boot::ImageIdentity{.version = "steps", .elfSha = std::nullopt};
}

/// The power side: a gate of fakes and a charger whose bus never opened.
// uses-cert: stamp GOLD 9A35-D9D2-8918-9C77
struct PowerRig {
    platform_test::FakePowerDomain domain;
    composition::LateI2cBus chargerBus;
    power::Bq25896 charger{chargerBus};
    power::PowerBoot power{power::PowerBootParts{
        .gate = domain.gate,
        .charger = charger,
        .limit = *power::ChargeLimit::make(power::kMaxCharge)}};
};

/// The memory side: a fake EEPROM and the time it waits with.
// uses-cert: stamp GOLD 117C-F7F8-F637-F638
struct MemoryRig {
    storage_test::FakeEepromBus eepromBus;
    storage_test::FakeTime time;
    storage::Eeprom24 eeprom{storage::Eeprom24::Parts{
        .bus = eepromBus, .clock = time, .yield = time}};
};

/// The steps over the power and memory sides.
// uses-cert: stamp GOLD 59EA-A05F-8825-869A
struct StepsRig {
    PowerRig side;
    MemoryRig memory;
    composition::PlatformChecks checks;
    diag_test::FakeClock clock;
    composition::AppIdentityCache identity{testImage()};
    composition::PlatformSteps steps{composition::PlatformStepParts{
        .power = side.power, .eeprom = memory.eeprom, .checks = checks,
        .identity = identity, .clock = clock}};
};

/// Puts the test identifier where the EEPROM keeps it.
// uses-cert: stamp GOLD 3B04-2878-2C15-F004
void preloadEui(StepsRig& rig)
{
    std::ranges::copy(storage_test::kEui,
                      rig.memory.eepromBus.memory().begin() +
                          storage::kEepromEuiAddress);
}

}  // namespace

// uses-cert: stamp GOLD 1E29-3405-3933-DA70
TEST(PlatformSteps, ChecksReadNotRunBeforeTheSteps)
{
    const StepsRig rig;
    EXPECT_EQ(rig.checks.charger.read().outcome, diag::Outcome::NotRun);
    EXPECT_EQ(rig.checks.eui64.read().outcome, diag::Outcome::NotRun);
}

// uses-cert: stamp GOLD E1F8-D447-9356-1F29
TEST(PlatformSteps, AChargerWithoutBusFailsAndTheEepromStillRuns)
{
    StepsRig rig;
    preloadEui(rig);
    rig.steps.run();
    EXPECT_EQ(rig.checks.charger.read().outcome, diag::Outcome::Failed);
    EXPECT_EQ(rig.checks.eui64.read().outcome, diag::Outcome::Passed);
    EXPECT_TRUE(rig.identity.identity().eui64.has_value());
}

// uses-cert: stamp GOLD 5822-9448-2D56-C2AC
TEST(PlatformSteps, TheAnalogDomainIsOffAfterTheSteps)
{
    StepsRig rig;
    rig.steps.run();
    EXPECT_FALSE(rig.side.domain.rails.analogEnabled());
}

// uses-cert: stamp GOLD BDF5-8CD9-A996-AA79
TEST(PlatformSteps, ABlankEepromFailsAndLeavesTheIdentifierEmpty)
{
    StepsRig rig;
    rig.steps.run();
    EXPECT_EQ(rig.checks.eui64.read().outcome, diag::Outcome::Failed);
    EXPECT_FALSE(rig.identity.identity().eui64.has_value());
}

// uses-cert: stamp GOLD C001-070F-4699-597A
TEST(PlatformSteps, KeepsTheOutcomeOfThePowerBoot)
{
    StepsRig rig;
    EXPECT_FALSE(rig.steps.startup().has_value());
    rig.steps.run();
    EXPECT_EQ(rig.steps.startup().error(), platform::PlatformError::Driver);
}

// uses-cert: stamp GOLD 8370-976E-7926-B2F1
TEST(PlatformSteps, WritesNothingToTheEeprom)
{
    StepsRig rig;
    preloadEui(rig);
    const auto before = rig.memory.eepromBus.memory();
    rig.steps.run();
    EXPECT_EQ(rig.memory.eepromBus.memory(), before);
}

/// The identifier read at the start still counts for the confirm when the
/// hour of the trial is over: its pass has an instant and no age limit.
// uses-cert: stamp GOLD 9FC5-89B4-F0B8-AAC9
TEST(PlatformSteps, TheIdentifierStillCountsAfterTheHourOfTheTrial)
{
    StepsRig rig;
    preloadEui(rig);
    rig.steps.run();
    diag::DiagRegistry registry{rig.clock, diag_test::allExpected()};
    ASSERT_TRUE(registry.add(diag::PeripheralCheck::Eui64, rig.checks.eui64));
    rig.clock.uptime = diag_test::kTenMinutesMs;
    EXPECT_EQ(registry.reading(diag::PeripheralCheck::Eui64).outcome,
              diag::Outcome::Passed);
    rig.clock.uptime = diag_test::kSixtyOneMinutesMs;
    EXPECT_EQ(registry.reading(diag::PeripheralCheck::Eui64).outcome,
              diag::Outcome::Passed);
}
