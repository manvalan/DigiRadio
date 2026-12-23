// uses-cert: stamp-file GOLD 1FE9-83C4-2A68-AE54
/// @file
/// Host tests of the check of the battery faults of the charger.

#include <expected>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "diag_board/battery_check.hpp"
#include "diag_board/charger_observers.hpp"
#include "diag_test_constants.hpp"

namespace {

using diag::Outcome;
using platform::PlatformError;

/// A status read with the given latched and present faults.
// uses-cert: stamp GOLD 5A24-B28E-F0FC-EA8A
power::ChargerStatus withFaults(std::uint8_t latched, std::uint8_t current)
{
    return {power::ChargePhase::NotCharging,
            power::InputPower::NotGood,
            {power::FaultSet{power::ChargerByte{latched}},
             power::FaultSet{power::ChargerByte{current}}}};
}

/// Expects the reading of the check.
// uses-cert: stamp GOLD 45D4-8421-43E1-E0B0
void expectReading(const diag::IDiagCheck& check, Outcome outcome,
                   std::string_view detail)
{
    const auto reading = check.read();
    EXPECT_EQ(reading.outcome, outcome);
    EXPECT_EQ(std::string_view{reading.detail.data()}, detail);
}

}  // namespace

// uses-cert: stamp GOLD 9B35-F84D-5CA9-6BAA
TEST(BatteryCheck, IsNotReadBeforeAStatus)
{
    const diag::BatteryCheck check;
    expectReading(check, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD 525B-6F35-6F4A-70BB
TEST(BatteryCheck, PassesWithNoPresentBatteryOrNtcFault)
{
    diag::BatteryCheck check;
    check.onStatus(withFaults(diag_test::kBatteryFaultOnly,
                              diag_test::kChargerFaultsOnly),
                   1);
    expectReading(check, Outcome::Passed, "ok");
    EXPECT_EQ(check.read().takenAtMs, 1U);
}

// uses-cert: stamp GOLD AB2D-DB75-F2D3-8FAD
TEST(BatteryCheck, FailsOnAPresentBatteryFault)
{
    diag::BatteryCheck check;
    check.onStatus(withFaults(0, diag_test::kBatteryFaultOnly), 1);
    expectReading(check, Outcome::Failed, "battery_fault");
}

// uses-cert: stamp GOLD 4B4A-2435-2452-4332
TEST(BatteryCheck, FailsOnAPresentNtcFault)
{
    diag::BatteryCheck check;
    check.onStatus(withFaults(0, diag_test::kNtcFaultOnly), 1);
    expectReading(check, Outcome::Failed, "ntc_fault");
}

// uses-cert: stamp GOLD D5E8-7FAA-D219-29E1
TEST(BatteryCheck, FailsWithTheErrorOfTheBus)
{
    const std::pair<PlatformError, std::string_view> cases[] = {
        {PlatformError::Nack, "nack"},
        {PlatformError::Timeout, "timeout"},
        {PlatformError::WrongDevice, "wrong_device"},
        {PlatformError::Driver, "bus_error"}};
    for (const auto& [error, word] : cases) {
        diag::BatteryCheck check;
        check.onStatus(std::unexpected(error), 1);
        expectReading(check, Outcome::Failed, word);
    }
}

// uses-cert: stamp GOLD 4664-6EBC-F9B4-853E
TEST(ChargerObservers, GivesBothTheSameReading)
{
    diag::BatteryCheck first;
    diag::BatteryCheck second;
    diag::ChargerObservers both{first, second};
    both.onStatus(withFaults(0, 0), 1);
    expectReading(first, Outcome::Passed, "ok");
    expectReading(second, Outcome::Passed, "ok");
}
