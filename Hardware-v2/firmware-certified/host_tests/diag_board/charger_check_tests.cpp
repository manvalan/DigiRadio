// uses-cert: stamp-file GOLD 6302-D8BA-DDC8-5A3A
/// @file
/// Host tests of the check of the charger.

#include <expected>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "diag_board/battery_check.hpp"
#include "diag_board/charger_check.hpp"
#include "diag_board/charger_observers.hpp"
#include "diag_board_test_constants.hpp"
#include "diag_test_constants.hpp"
#include "expect_reading.hpp"

namespace {

using diag::ChargerCheck;
using diag::Outcome;
using diag_test::expectReading;
using platform::PlatformError;
using power::BatteryFitted;

/// Uptime of the start.
constexpr core::Instant<core::ms> kStart{diag_test::kFirstReadAt};

/// A charger whose REG14 named a BQ25896.
constexpr auto kKnown = power::ChargerIdentity::Confirmed;

/// A status read with the given latched and present faults.
// uses-cert: stamp GOLD AF3D-38BF-9FFA-DC34
power::ChargerStatus withFaults(std::uint8_t latched, std::uint8_t present)
{
    return {power::ChargePhase::NotCharging,
            power::InputPower::NotGood,
            {power::FaultSet{power::ChargerByte{latched}},
             power::FaultSet{power::ChargerByte{present}}}};
}

/// Tells the check that the safe configuration worked.
// uses-cert: stamp GOLD 53F8-8BD0-7B06-8752
void configure(ChargerCheck& check)
{
    check.onSafeConfig(power::StartupReport{}, kKnown, kStart);
}

}  // namespace

// uses-cert: stamp GOLD 19BF-7C43-0ACA-102D
TEST(ChargerCheck, IsNotReadBeforeAnything)
{
    const ChargerCheck check{BatteryFitted::No};
    expectReading(check, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD 0F62-0427-6131-27C1
TEST(ChargerCheck, ConfiguredButNeverReadIsNotRead)
{
    ChargerCheck check{BatteryFitted::No};
    configure(check);
    expectReading(check, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD 0DE1-9F59-0684-7159
TEST(ChargerCheck, ACleanStatusWithoutAConfigurationIsNotAPass)
{
    ChargerCheck check{BatteryFitted::No};
    check.onStatus(std::unexpected(PlatformError::Nack),
                   diag_test::kFirstReadMs);
    check.onStatus(withFaults(0, 0), diag_test::kLaterReadMs);
    expectReading(check, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD C91A-C082-6ED8-93E8
TEST(ChargerCheck, PassesWhenConfiguredAndReadClean)
{
    ChargerCheck check{BatteryFitted::Yes};
    configure(check);
    check.onStatus(withFaults(diag_test::kChargerFaultsOnly, 0),
                   diag_test::kLaterReadMs);
    expectReading(check, Outcome::Passed, "ok");
    EXPECT_EQ(check.read().takenAtMs, diag_test::kLaterReadMs);
}

// uses-cert: stamp GOLD 5C44-3564-5017-8C4D
TEST(ChargerCheck, FailsWithTheErrorOfTheConfiguration)
{
    const std::pair<PlatformError, std::string_view> cases[] = {
        {PlatformError::Timeout, "safe_config_timeout"},
        {PlatformError::Nack, "safe_config_nack"},
        {PlatformError::Busy, "safe_config_busy"},
        {PlatformError::BadArgument, "safe_config_bad_argument"},
        {PlatformError::Driver, "safe_config_driver"},
        {PlatformError::OtaInProgress, "safe_config_ota_in_progress"},
        {PlatformError::WrongDevice, "safe_config_wrong_device"},
        {PlatformError::WriteProtected, "safe_config_write_protected"},
        {PlatformError::ChargerNotIdentified,
         "safe_config_charger_not_identified"},
        {PlatformError::RestartPending, "safe_config_restart_pending"},
        {PlatformError::Denied, "safe_config_denied"},
        {PlatformError::NotPowered, "bus_unavailable"}};
    for (const auto& [error, word] : cases) {
        ChargerCheck check{BatteryFitted::No};
        check.onSafeConfig(std::unexpected(error), kKnown, kStart);
        expectReading(check, Outcome::Failed, word);
        EXPECT_EQ(check.read().takenAtMs, diag_test::kFirstReadMs);
    }
}

// uses-cert: stamp GOLD 9130-1F29-6394-C60D
TEST(ChargerCheck, AFailedConfigurationOutlivesACleanStatus)
{
    ChargerCheck check{BatteryFitted::No};
    check.onSafeConfig(std::unexpected(PlatformError::Nack), kKnown,
                       kStart);
    check.onStatus(withFaults(0, 0), diag_test::kLaterReadMs);
    expectReading(check, Outcome::Failed, "safe_config_nack");
}

// uses-cert: stamp GOLD 7B18-9A1C-5B99-672B
TEST(ChargerCheck, FailsWithTheErrorOfTheStatus)
{
    const std::pair<PlatformError, std::string_view> cases[] = {
        {PlatformError::Nack, "nack"},
        {PlatformError::Timeout, "timeout"},
        {PlatformError::WrongDevice, "wrong_device"},
        {PlatformError::Driver, "bus_error"},
        {PlatformError::NotPowered, "bus_unavailable"}};
    for (const auto& [error, word] : cases) {
        ChargerCheck check{BatteryFitted::No};
        configure(check);
        check.onStatus(std::unexpected(error), diag_test::kLaterReadMs);
        expectReading(check, Outcome::Failed, word);
    }
}

// uses-cert: stamp GOLD 75C4-BD03-EC92-9629
TEST(ChargerCheck, FailsOnAPresentFaultWithItsByte)
{
    ChargerCheck check{BatteryFitted::No};
    configure(check);
    check.onStatus(withFaults(0, diag_test::kWatchdogAndBoostFault),
                   diag_test::kLaterReadMs);
    expectReading(check, Outcome::Failed, "fault_0xC0");
}

// uses-cert: stamp GOLD 9C41-8929-9454-61D5
TEST(ChargerCheck, IgnoresTheBatteryFaultsWithoutABattery)
{
    for (const auto faults : {diag_test::kBatteryFaultOnly,
                              diag_test::kNtcFaultOnly}) {
        ChargerCheck check{BatteryFitted::No};
        configure(check);
        check.onStatus(withFaults(0, faults), diag_test::kLaterReadMs);
        expectReading(check, Outcome::Passed, "ok");
    }
}

// uses-cert: stamp GOLD E526-E00E-AD32-A6C1
TEST(ChargerCheck, FailsOnABatteryFaultWithABattery)
{
    ChargerCheck check{BatteryFitted::Yes};
    configure(check);
    check.onStatus(withFaults(0, diag_test::kBatteryFaultOnly),
                   diag_test::kLaterReadMs);
    expectReading(check, Outcome::Failed, "fault_0x08");
}

// uses-cert: stamp GOLD 9BC0-FB67-E604-F3D3
TEST(ChargerCheck, ReportsTheWholeByteWhenAnotherFaultRemains)
{
    ChargerCheck check{BatteryFitted::No};
    configure(check);
    check.onStatus(withFaults(0, diag_test::kBatteryAndInputFault),
                   diag_test::kLaterReadMs);
    expectReading(check, Outcome::Failed, "fault_0x18");
}

// uses-cert: stamp GOLD B552-D30A-5335-2CB1
TEST(ChargerObservers, GivesTheChargerAndTheBatteryTheSameReading)
{
    ChargerCheck charger{BatteryFitted::Yes};
    diag::BatteryCheck battery;
    diag::ChargerObservers both{charger, battery};
    configure(charger);
    both.onStatus(withFaults(0, diag_test::kBatteryFaultOnly),
                  diag_test::kLaterReadMs);
    expectReading(charger, Outcome::Failed, "fault_0x08");
    expectReading(battery, Outcome::Failed, "battery_fault");
}
