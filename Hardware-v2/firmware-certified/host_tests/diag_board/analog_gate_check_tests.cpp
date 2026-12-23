// uses-cert: stamp-file GOLD 89B8-5438-C442-F577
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

// uses-cert: stamp GOLD 1CD3-8490-A2EA-B803
TEST(AnalogGateCheck, IsNotReadBeforeBootSafe)
{
    const diag::AnalogGateCheck check;
    EXPECT_EQ(check.read().outcome, Outcome::NotRun);
    EXPECT_STREQ(check.read().detail.data(), "not_read");
}

// uses-cert: stamp GOLD 4FB9-3F0E-6799-9775
TEST(AnalogGateCheck, PassesWhenBootSafeSucceeded)
{
    diag::AnalogGateCheck check;
    check.onBootSafe(platform::PlatformStatus{}, 1);
    EXPECT_EQ(check.read().outcome, Outcome::Passed);
    EXPECT_STREQ(check.read().detail.data(), "ok");
    EXPECT_EQ(check.read().takenAtMs, 1U);
}

// uses-cert: stamp GOLD 463A-9190-7D91-E33D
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
// uses-cert: stamp GOLD 85D3-D958-C4E0-FA68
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
// uses-cert: stamp GOLD 31A8-6595-DD93-BE1E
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
