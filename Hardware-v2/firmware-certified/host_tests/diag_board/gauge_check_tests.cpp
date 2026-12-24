// uses-cert: stamp-file GOLD B7F8-A46C-B716-098C
/// @file
/// Host tests of the check of the fuel gauge.

#include <expected>
#include <optional>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "diag_board/gauge_check.hpp"
#include "diag_board_test_constants.hpp"
#include "expect_reading.hpp"

namespace {

using diag::GaugeCheck;
using diag::Outcome;
using diag_test::expectReading;
using platform::PlatformError;
using power::GaugePresence;

/// A reading of a gauge that answered with these figures.
// uses-cert: stamp GOLD 9CF7-A9FE-9A31-20B5
power::GaugeReading present(core::Voltage<core::mV> voltage,
                            std::uint16_t charge)
{
    return {GaugePresence::Present,
            power::BatteryLevel{voltage, power::StateOfCharge{charge}}};
}

/// A reading of a charged battery.
// uses-cert: stamp GOLD 4411-B34F-AF67-F5BD
power::GaugeReading healthy()
{
    return present(diag_test::kCellVoltage, diag_test::kChargeRegister);
}

}  // namespace

// uses-cert: stamp GOLD 6180-0A57-937D-9E93
TEST(GaugeCheck, IsNotReadBeforeAReading)
{
    const GaugeCheck check;
    expectReading(check, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD 0ADC-B8C7-B619-0C93
TEST(GaugeCheck, IsWarmingInTheFirstSecond)
{
    GaugeCheck check;
    check.onReading(healthy(), diag_test::kStillWarmingMs);
    expectReading(check, Outcome::NotRun, "warming");
}

// uses-cert: stamp GOLD E2F4-5213-3919-4C04
TEST(GaugeCheck, PassesOnAPlausibleReadingAfterTheWarmUp)
{
    GaugeCheck check;
    check.onReading(healthy(), diag_test::kWarmedUpMs);
    expectReading(check, Outcome::Passed, "ok");
    EXPECT_EQ(check.read().takenAtMs, diag_test::kWarmedUpMs);
}

// uses-cert: stamp GOLD A2C3-7655-3E3A-431D
TEST(GaugeCheck, FailsWithoutAGauge)
{
    GaugeCheck check;
    check.onReading(
        power::GaugeReading{GaugePresence::Absent, std::nullopt},
        diag_test::kFirstReadMs);
    expectReading(check, Outcome::Failed, "absent");
}

// uses-cert: stamp GOLD C3F8-B8C6-69D3-876C
TEST(GaugeCheck, TellsAForeignDeviceFromABusError)
{
    const std::pair<PlatformError, std::string_view> cases[] = {
        {PlatformError::WrongDevice, "not_a_gauge"},
        {PlatformError::Timeout, "bus_error"},
        {PlatformError::Driver, "bus_error"}};
    for (const auto& [error, word] : cases) {
        GaugeCheck check;
        check.onReading(std::unexpected(error), diag_test::kFirstReadMs);
        expectReading(check, Outcome::Failed, word);
    }
}

// uses-cert: stamp GOLD CCA6-D649-46CD-58AA
TEST(GaugeCheck, FailsOnFiguresNoCellGives)
{
    const power::GaugeReading cases[] = {
        present(core::Voltage<core::mV>{0}, diag_test::kChargeRegister),
        present(diag_test::kBlankCellVoltage, diag_test::kChargeRegister),
        present(diag_test::kCellVoltage, diag_test::kBlankRegister),
        {GaugePresence::Present, std::nullopt}};
    for (const auto& reading : cases) {
        GaugeCheck check;
        check.onReading(reading, diag_test::kFirstReadMs);
        expectReading(check, Outcome::Failed, "implausible");
    }
}

// uses-cert: stamp GOLD ABEC-A385-D08A-1F91
TEST(GaugeCheck, TakesAVoltageJustBelowTheFullScale)
{
    GaugeCheck check;
    check.onReading(present(diag_test::kBelowFullScale,
                            diag_test::kChargeRegister),
                    diag_test::kFirstReadMs);
    expectReading(check, Outcome::Passed, "ok");
}
