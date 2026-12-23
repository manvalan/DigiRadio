// uses-cert: stamp-file GOLD 0F61-DA8E-E09D-ADFF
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
// uses-cert: stamp GOLD 10F0-084B-AF73-E433
power::GaugeReading present(core::Voltage<core::mV> voltage,
                            std::uint16_t charge)
{
    return {GaugePresence::Present,
            power::BatteryLevel{voltage, power::StateOfCharge{charge}}};
}

/// A reading of a charged battery.
// uses-cert: stamp GOLD E19C-2440-856F-1519
power::GaugeReading healthy()
{
    return present(diag_test::kCellVoltage, diag_test::kChargeRegister);
}

}  // namespace

// uses-cert: stamp GOLD 2032-C011-7360-B1BB
TEST(GaugeCheck, IsNotReadBeforeAReading)
{
    const GaugeCheck check;
    expectReading(check, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD 0F2E-C5AB-CD9C-02DF
TEST(GaugeCheck, IsWarmingInTheFirstSecond)
{
    GaugeCheck check;
    check.onReading(healthy(), diag_test::kStillWarmingMs);
    expectReading(check, Outcome::NotRun, "warming");
}

// uses-cert: stamp GOLD 08EF-CB76-C100-4194
TEST(GaugeCheck, PassesOnAPlausibleReadingAfterTheWarmUp)
{
    GaugeCheck check;
    check.onReading(healthy(), diag_test::kWarmedUpMs);
    expectReading(check, Outcome::Passed, "ok");
    EXPECT_EQ(check.read().takenAtMs, diag_test::kWarmedUpMs);
}

// uses-cert: stamp GOLD 5068-9054-FD12-C0B5
TEST(GaugeCheck, FailsWithoutAGauge)
{
    GaugeCheck check;
    check.onReading(
        power::GaugeReading{GaugePresence::Absent, std::nullopt},
        diag_test::kFirstReadMs);
    expectReading(check, Outcome::Failed, "absent");
}

// uses-cert: stamp GOLD 593E-2C24-EE86-366C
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

// uses-cert: stamp GOLD 34AB-E82D-268B-604C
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

// uses-cert: stamp GOLD 2954-7C40-0912-B574
TEST(GaugeCheck, TakesAVoltageJustBelowTheFullScale)
{
    GaugeCheck check;
    check.onReading(present(diag_test::kBelowFullScale,
                            diag_test::kChargeRegister),
                    diag_test::kFirstReadMs);
    expectReading(check, Outcome::Passed, "ok");
}
