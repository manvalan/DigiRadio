// uses-cert: stamp-file GOLD 2951-1D6F-F79C-15C1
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
// uses-cert: stamp GOLD A09B-B465-9C07-4F99
power::ChargerStatus withFaults(std::uint8_t latched, std::uint8_t current)
{
    return {power::ChargePhase::NotCharging,
            power::InputPower::NotGood,
            {power::FaultSet{power::ChargerByte{latched}},
             power::FaultSet{power::ChargerByte{current}}}};
}

/// Expects the reading of the check.
// uses-cert: stamp GOLD 28A7-CC0C-B181-D082
void expectReading(const diag::IDiagCheck& check, Outcome outcome,
                   std::string_view detail)
{
    const auto reading = check.read();
    EXPECT_EQ(reading.outcome, outcome);
    EXPECT_EQ(std::string_view{reading.detail.data()}, detail);
}

}  // namespace

// uses-cert: stamp GOLD 97D7-8815-0341-74F4
TEST(BatteryCheck, IsNotReadBeforeAStatus)
{
    const diag::BatteryCheck check;
    expectReading(check, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD 1EF4-D829-AC43-F2C0
TEST(BatteryCheck, PassesWithNoPresentBatteryOrNtcFault)
{
    diag::BatteryCheck check;
    check.onStatus(withFaults(diag_test::kBatteryFaultOnly,
                              diag_test::kChargerFaultsOnly),
                   1);
    expectReading(check, Outcome::Passed, "ok");
    EXPECT_EQ(check.read().takenAtMs, 1U);
}

// uses-cert: stamp GOLD B61A-3062-5CCD-6699
TEST(BatteryCheck, FailsOnAPresentBatteryFault)
{
    diag::BatteryCheck check;
    check.onStatus(withFaults(0, diag_test::kBatteryFaultOnly), 1);
    expectReading(check, Outcome::Failed, "battery_fault");
}

// uses-cert: stamp GOLD B75C-E379-38B5-5E64
TEST(BatteryCheck, FailsOnAPresentNtcFault)
{
    diag::BatteryCheck check;
    check.onStatus(withFaults(0, diag_test::kNtcFaultOnly), 1);
    expectReading(check, Outcome::Failed, "ntc_fault");
}

// uses-cert: stamp GOLD 23D5-A5D1-C3ED-CC14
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

// uses-cert: stamp GOLD F76B-EB08-A1E4-937C
TEST(ChargerObservers, GivesBothTheSameReading)
{
    diag::BatteryCheck first;
    diag::BatteryCheck second;
    diag::ChargerObservers both{first, second};
    both.onStatus(withFaults(0, 0), 1);
    expectReading(first, Outcome::Passed, "ok");
    expectReading(second, Outcome::Passed, "ok");
}
