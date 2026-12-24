// uses-cert: stamp-file GOLD 509E-2350-593C-AEE0
/// @file
/// Host tests of the peripheral checks as the API reports them.

#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "diag_api/boot_checks.hpp"
#include "diag_api/peripheral_checks.hpp"
#include "diag_fakes.hpp"

namespace {

using api::CheckOutcome;
using diag::Outcome;

/// A check that fills the whole buffer and leaves no NUL.
// uses-cert: stamp GOLD 74CD-DAF5-0FD2-6C80
class UnterminatedCheck final : public diag::IDiagCheck {
public:
    // uses-cert: stamp GOLD 214A-AAB0-B166-E2DE
    [[nodiscard]] diag::Reading read() const override
    {
        diag::Reading reading;
        reading.detail.fill('x');
        return reading;
    }
};

/// The word the API reports for the check of U7.
// uses-cert: stamp GOLD 31BF-89A2-B020-DEDF
CheckOutcome u7OutcomeOf(const diag::DiagRegistry& registry)
{
    const auto views = diag::peripheralChecks(registry);
    return views.at(diag_test::kU7At).outcome;
}

}  // namespace

// uses-cert: stamp GOLD 9A42-2222-E62B-3C67
TEST(PeripheralChecks, ReportsEveryCheckInTheExpectedOrder)
{
    const diag_test::FilledRegistry filled;
    const auto views = diag::peripheralChecks(filled.registry);
    ASSERT_EQ(views.size(), diag::kPeripheralCheckCount);
    for (std::size_t at = 0; at < views.size(); ++at) {
        EXPECT_EQ(views[at].name, diag::kPeripheralCheckNames[at]);
    }
}

// uses-cert: stamp GOLD 3D20-E202-1A85-28F4
TEST(PeripheralChecks, MapsOutcomeAndDetail)
{
    diag_test::FilledRegistry filled;
    filled.checks[1].outcome = Outcome::Failed;
    filled.checks[1].detail = "absent";
    filled.checks[2].outcome = Outcome::NotRun;
    const auto views = diag::peripheralChecks(filled.registry);
    EXPECT_EQ(views.at(0).outcome, CheckOutcome::MeasuredOk);
    EXPECT_EQ(views.at(1).outcome, CheckOutcome::MeasuredFailed);
    EXPECT_EQ(views.at(1).detail, "absent");
    EXPECT_EQ(views.at(2).outcome, CheckOutcome::NotRun);
}

// uses-cert: stamp GOLD 5DC1-3EFA-9365-8B8A
TEST(PeripheralChecks, UnregisteredChecksAreSkippedNeverOk)
{
    const diag_test::FakeClock clock;
    const diag::DiagRegistry registry{clock,
                                        diag_test::allExpected()};
    for (const auto& view : diag::peripheralChecks(registry)) {
        EXPECT_EQ(view.outcome, CheckOutcome::NotRun);
        EXPECT_EQ(view.detail, "not_registered");
    }
}

// uses-cert: stamp GOLD 2D09-F096-D27C-99C3
TEST(PeripheralChecks, UnterminatedDetailStopsAtTheBufferEnd)
{
    const diag_test::FakeClock clock;
    diag::DiagRegistry registry{clock,
                                        diag_test::allExpected()};
    const UnterminatedCheck check;
    ASSERT_TRUE(registry.add(diag::PeripheralCheck::Charger, check));
    EXPECT_EQ(diag::peripheralChecks(registry).front().detail,
              std::string(diag::kDetailSize, 'x'));
}

// uses-cert: stamp GOLD 9B9A-FD20-1841-EB87
TEST(PeripheralChecks, ARefusedRegistrationAddsTheRegistryError)
{
    diag_test::FilledRegistry filled;
    const diag_test::FakeCheck other;
    ASSERT_FALSE(filled.registry.add(diag::PeripheralCheck::Bt, other));
    const auto views = diag::peripheralChecks(filled.registry);
    ASSERT_EQ(views.size(), diag::kPeripheralCheckCount + 1);
    EXPECT_EQ(views.front().name, diag::kPeripheralCheckNames.front());
    EXPECT_EQ(views.back().name, "registry");
    EXPECT_EQ(views.back().outcome, CheckOutcome::MeasuredFailed);
    EXPECT_EQ(views.back().detail, "registry_error");
}

// uses-cert: stamp GOLD B0B6-D71D-0C65-18C4
TEST(BootChecks, ReportsTheSixChapterOneChecksAndNotPeripherals)
{
    const auto views = diag::bootChecks(boot::SelfTestReport{});
    const std::vector<std::string> names = {
        "nvs",         "wifi",       "http_loopback", "task_heartbeat",
        "guard_write", "safe_slot"};
    ASSERT_EQ(views.size(), names.size());
    for (std::size_t at = 0; at < views.size(); ++at) {
        EXPECT_EQ(views[at].name, names[at]);
        EXPECT_EQ(views[at].outcome, CheckOutcome::NotRun);
    }
}

// uses-cert: stamp GOLD E423-EB2B-1176-D011
TEST(BootChecks, MapsPassedAndFailed)
{
    boot::SelfTestReport report;
    report.record(boot::CheckId::Nvs, boot::CheckResult::Passed);
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    const auto views = diag::bootChecks(report);
    EXPECT_EQ(views.at(0).outcome, CheckOutcome::MeasuredOk);
    EXPECT_EQ(views.at(1).outcome, CheckOutcome::MeasuredFailed);
    EXPECT_EQ(views.at(2).outcome, CheckOutcome::NotRun);
}

/// Not blocking is not passing: without a reading U7 is reported NotRun.
// uses-cert: stamp GOLD 3B5A-EA0B-400B-3A99
TEST(PeripheralChecks, U7WithoutAReadingIsNeverReportedAsAPass)
{
    const diag_test::FilledRegistry absent{diag_test::kU7At};
    EXPECT_EQ(u7OutcomeOf(absent.registry), CheckOutcome::NotRun);
    diag_test::FilledRegistry filled;
    auto& u7 = filled.checks[diag_test::kU7At];
    u7.outcome = Outcome::NotRun;
    EXPECT_EQ(u7OutcomeOf(filled.registry), CheckOutcome::NotRun);
    u7.outcome = Outcome::Passed;
    u7.takenAtMs.reset();
    EXPECT_EQ(u7OutcomeOf(filled.registry), CheckOutcome::NotRun);
}

/// The true failure of U7 reaches the API.
// uses-cert: stamp GOLD 9C0F-91B8-964E-E511
TEST(PeripheralChecks, AFailedU7IsReportedAsFailed)
{
    diag_test::FilledRegistry filled;
    filled.checks[diag_test::kU7At].outcome = Outcome::Failed;
    EXPECT_EQ(u7OutcomeOf(filled.registry), CheckOutcome::MeasuredFailed);
}
