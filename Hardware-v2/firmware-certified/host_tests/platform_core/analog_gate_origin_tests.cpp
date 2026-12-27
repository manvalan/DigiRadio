// uses-cert: stamp-file GOLD 7AED-D9EA-E51B-4AFA
/// @file
/// The gate records who caused a power-up together with its epoch, in one
/// value, so that no reader sees a new epoch with the cause of the one
/// before (condition 11 of sveglie-timer-ora.md, addition of 27/12).

#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "../power_core/person_command.hpp"
#include "command_key_for_tests.hpp"
#include "gate_rig.hpp"
#include "platform/analog_gate.hpp"
#include "power_test_constants.hpp"

namespace {

using core::PoweredBy;
using platform_test::FakePowerDomain;
using platform_test::kPowerOn;

/// The token of an alarm.
// uses-cert: stamp GOLD FB76-8BFE-7E14-E37D
platform::ExplicitCommand alarmCommand()
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::Alarm);
}

/// Powers the domain up with that command, from off.
// uses-cert: stamp GOLD BF41-4CBD-CB3E-CB25
void powerUp(FakePowerDomain& domain, const platform::ExplicitCommand& token)
{
    ASSERT_EQ(domain.gate.enableAnalog(token, kPowerOn),
              platform::PowerChange::PoweredOn);
}

}  // namespace

// uses-cert: stamp GOLD 1747-497E-3278-27FA
TEST(AnalogGateOrigin, AnAlarmCommandStartsAnAlarmEpoch)
{
    FakePowerDomain domain;

    powerUp(domain, alarmCommand());

    EXPECT_EQ(domain.gate.powerEpoch().poweredBy(), PoweredBy::Alarm);
    EXPECT_NE(domain.gate.powerEpoch(), core::PowerEpoch::first());
}

// uses-cert: stamp GOLD 1BA4-CCFA-7DBC-FD38
TEST(AnalogGateOrigin, APersonPowerUpAfterAnAlarmOneIsThePersons)
{
    FakePowerDomain domain;
    powerUp(domain, alarmCommand());
    ASSERT_TRUE(domain.gate.shutDown().has_value());

    powerUp(domain, power_test::command());

    EXPECT_EQ(domain.gate.powerEpoch().poweredBy(), PoweredBy::Other);
}

/// An alarm finding the domain on starts no epoch: the power-up stays the
/// person's.
// uses-cert: stamp GOLD ECFA-8306-118B-FCAB
TEST(AnalogGateOrigin, AnAlarmOnADomainAlreadyOnChangesNothing)
{
    FakePowerDomain domain;
    powerUp(domain, power_test::command());
    const core::PowerEpoch before = domain.gate.powerEpoch();

    EXPECT_EQ(domain.gate.enableAnalog(alarmCommand(), kPowerOn),
              platform::PowerChange::Unchanged);

    EXPECT_EQ(domain.gate.powerEpoch(), before);
    EXPECT_EQ(before.poweredBy(), PoweredBy::Other);
}

namespace {

/// The values the gate writes over these rounds, in order.
// uses-cert: stamp GOLD F2CC-911E-3F0F-DB25
std::vector<core::PowerEpoch> writtenOver(int rounds)
{
    std::vector<core::PowerEpoch> written{core::PowerEpoch::first()};
    for (int round = 0; round < rounds; ++round) {
        written.push_back(written.back().next(PoweredBy::Alarm));
        written.push_back(written.back().next());
    }
    return written;
}

/// Each value another task saw, once for each change.
// uses-cert: stamp GOLD BBB0-A0BA-8921-5B4C
std::vector<core::PowerEpoch> readWhile(
    const FakePowerDomain& domain, const std::atomic<bool>& done)
{
    std::vector<core::PowerEpoch> seen{domain.gate.powerEpoch()};
    while (!done.load()) {
        const core::PowerEpoch now = domain.gate.powerEpoch();
        if (now != seen.back()) {
            seen.push_back(now);
        }
    }
    return seen;
}

}  // namespace

/// Read on another task while the gate powers up and down, as the restore
/// does. Every value read is one the gate wrote, never a new epoch with the
/// cause of the one before; run under ThreadSanitizer, it shows no race.
// uses-cert: stamp GOLD 29BC-5D86-5DD4-1E8E
TEST(AnalogGateOrigin, AnotherTaskReadsEpochAndCauseAsOne)
{
    FakePowerDomain domain;
    std::atomic<bool> done{false};
    std::vector<core::PowerEpoch> seen;
    std::thread reader(
        [&domain, &done, &seen] { seen = readWhile(domain, done); });
    for (int round = 0; round < platform_test::kOriginRounds; ++round) {
        powerUp(domain, alarmCommand());
        ASSERT_TRUE(domain.gate.shutDown().has_value());
        powerUp(domain, power_test::command());
        ASSERT_TRUE(domain.gate.shutDown().has_value());
    }
    done = true;
    reader.join();
    const auto written = writtenOver(platform_test::kOriginRounds);
    for (const core::PowerEpoch& value : seen) {
        EXPECT_NE(std::ranges::find(written, value), written.end());
    }
}
