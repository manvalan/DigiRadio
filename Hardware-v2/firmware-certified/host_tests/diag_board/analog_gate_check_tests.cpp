// uses-cert: stamp-file GOLD 5CD4-1218-D810-65A2
/// @file
/// Host tests of the check of the analog gate, judged by the real policy.

#include <array>
#include <expected>
#include <string_view>

#include <gtest/gtest.h>

#include "diag/self_test_with_peripherals.hpp"
#include "diag_board/analog_gate_check.hpp"
#include "diag_fakes.hpp"
#include "diag_test_constants.hpp"

namespace {

using diag::Outcome;
using platform::PlatformError;

constexpr auto kAnalogGateAt =
    static_cast<std::size_t>(diag::PeripheralCheck::AnalogGate);

}  // namespace

// uses-cert: stamp GOLD 8052-4A26-F75A-81CE
TEST(AnalogGateCheck, IsNotReadBeforeBootSafe)
{
    const diag::AnalogGateCheck check;
    EXPECT_EQ(check.read().outcome, Outcome::NotRun);
    EXPECT_STREQ(check.read().detail.data(), "not_read");
}

// uses-cert: stamp GOLD 4847-E8FC-9F5B-96B9
TEST(AnalogGateCheck, PassesWhenBootSafeSucceeded)
{
    diag::AnalogGateCheck check;
    check.onBootSafe(platform::PlatformStatus{}, 1);
    EXPECT_EQ(check.read().outcome, Outcome::Passed);
    EXPECT_STREQ(check.read().detail.data(), "ok");
    EXPECT_EQ(check.read().takenAtMs, 1U);
}

// uses-cert: stamp GOLD 5A82-67EF-C5FB-90CE
TEST(AnalogGateCheck, FailsWithTheReasonOfBootSafe)
{
    const std::array<std::string_view, diag_test::kErrorCount> words = {
        "bootsafe_timeout",      "bootsafe_nack",
        "bootsafe_busy",         "bootsafe_bad_argument",
        "bootsafe_not_powered",  "bootsafe_driver",
        "bootsafe_ota_in_progress",  "bootsafe_wrong_device"};
    for (std::size_t at = 0; at < words.size(); ++at) {
        diag::AnalogGateCheck check;
        check.onBootSafe(std::unexpected(static_cast<PlatformError>(at)), 1);
        EXPECT_EQ(check.read().outcome, Outcome::Failed);
        EXPECT_EQ(std::string_view{check.read().detail.data()}, words[at]);
    }
}

/// Errors added after the first table have their own words too.
// uses-cert: stamp GOLD AA99-77E8-6600-4C8E
TEST(AnalogGateCheck, NamesTheLaterErrorsOfBootSafe)
{
    diag::AnalogGateCheck check;
    check.onBootSafe(std::unexpected(PlatformError::WriteProtected), 1);
    EXPECT_EQ(std::string_view{check.read().detail.data()},
              "bootsafe_write_protected");
    check.onBootSafe(std::unexpected(PlatformError::ChargerNotIdentified), 2);
    EXPECT_EQ(std::string_view{check.read().detail.data()},
              "bootsafe_charger_not_identified");
    check.onBootSafe(std::unexpected(PlatformError::Denied), 2);
    EXPECT_EQ(std::string_view{check.read().detail.data()},
              "bootsafe_denied");
}

/// A failed bootSafe() holds the confirm back.
// uses-cert: stamp GOLD 0189-FFD9-96C3-7D45
TEST(AnalogGateCheck, AFailedBootSafeIsNotConfirmed)
{
    diag_test::FilledRegistry filled{kAnalogGateAt};
    diag::AnalogGateCheck check;
    check.onBootSafe(std::unexpected(PlatformError::Driver), 0);
    ASSERT_TRUE(filled.registry.add(diag::PeripheralCheck::AnalogGate, check));
    EXPECT_EQ(filled.registry.summary(), Outcome::Failed);
    EXPECT_EQ(diag::confirmResultOf(filled.registry.summary(),
                                    filled.registry.registrations(),
                                    filled.registry.coverage()),
              boot::CheckResult::NotRun);
}
