// uses-cert: stamp-file GOLD 15D9-FA38-7584-D0CB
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
// uses-cert: stamp GOLD 8753-31B1-8A73-468D
boot::ImageIdentity testImage()
{
    return boot::ImageIdentity{.version = "steps", .elfSha = std::nullopt};
}

/// The power side: a gate of fakes and a charger whose bus never opened.
// uses-cert: stamp GOLD 8192-5500-F4EA-0E8B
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
// uses-cert: stamp GOLD 7B6A-D514-D828-C964
struct MemoryRig {
    storage_test::FakeEepromBus eepromBus;
    storage_test::FakeTime time;
    storage::Eeprom24 eeprom{storage::Eeprom24::Parts{
        .bus = eepromBus, .clock = time, .yield = time}};
};

/// The steps over the power and memory sides.
// uses-cert: stamp GOLD 6C72-1F52-9F66-32A2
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
// uses-cert: stamp GOLD EA65-0902-8CC9-1E79
void preloadEui(StepsRig& rig)
{
    std::ranges::copy(storage_test::kEui,
                      rig.memory.eepromBus.memory().begin() +
                          storage::kEepromEuiAddress);
}

}  // namespace

// uses-cert: stamp GOLD 2C9C-B41A-8810-EC80
TEST(PlatformSteps, ChecksReadNotRunBeforeTheSteps)
{
    const StepsRig rig;
    EXPECT_EQ(rig.checks.charger.read().outcome, diag::Outcome::NotRun);
    EXPECT_EQ(rig.checks.eui64.read().outcome, diag::Outcome::NotRun);
}

// uses-cert: stamp GOLD F422-986C-88F1-72FD
TEST(PlatformSteps, AChargerWithoutBusFailsAndTheEepromStillRuns)
{
    StepsRig rig;
    preloadEui(rig);
    rig.steps.run();
    EXPECT_EQ(rig.checks.charger.read().outcome, diag::Outcome::Failed);
    EXPECT_EQ(rig.checks.eui64.read().outcome, diag::Outcome::Passed);
    EXPECT_TRUE(rig.identity.identity().eui64.has_value());
}

// uses-cert: stamp GOLD DB77-69BB-BAC9-2748
TEST(PlatformSteps, TheAnalogDomainIsOffAfterTheSteps)
{
    StepsRig rig;
    rig.steps.run();
    EXPECT_FALSE(rig.side.domain.rails.analogEnabled());
}

// uses-cert: stamp GOLD 5A11-AA9B-4584-6D9D
TEST(PlatformSteps, ABlankEepromFailsAndLeavesTheIdentifierEmpty)
{
    StepsRig rig;
    rig.steps.run();
    EXPECT_EQ(rig.checks.eui64.read().outcome, diag::Outcome::Failed);
    EXPECT_FALSE(rig.identity.identity().eui64.has_value());
}

// uses-cert: stamp GOLD 0C6B-9B43-BE32-379D
TEST(PlatformSteps, KeepsTheOutcomeOfThePowerBoot)
{
    StepsRig rig;
    EXPECT_FALSE(rig.steps.startup().has_value());
    rig.steps.run();
    EXPECT_EQ(rig.steps.startup().error(), platform::PlatformError::Driver);
}

// uses-cert: stamp GOLD BA00-80CF-A2E1-9E8B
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
// uses-cert: stamp GOLD 0222-B22B-DA26-CAEB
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
