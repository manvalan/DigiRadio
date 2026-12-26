// uses-cert: stamp-file GOLD 82B1-039B-37D5-7A87
/// @file
/// Host tests of an image on trial whose stack does not start and which has
/// no safe image to leave for: it stays, retries the stack and is not
/// confirmed.

#include <cstddef>
#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "application_fixtures.hpp"
#include "../instant_at.hpp"
#include "test_constants.hpp"

namespace {

using boot::CheckId;
using boot::CheckResult;
using boot::NetworkStackStatus;
using boot::SafeReturnStatus;
using boot::StartOutcome;
using test_time::at;

/// Instant of the first retry, the failure being seen at the first tick.
constexpr core::Delay<core::ms> kFirstRetry =
    boot_test::kFailureSeenMs + boot_test::kRetryDueMs;

/// A board on trial, its stack down and the safe slot empty.
// uses-cert: stamp GOLD C9AF-1039-196B-D463
class SafeMissingTest : public ApplicationTest {
protected:
    // uses-cert: stamp GOLD 79D3-D86A-420A-0863
    SafeMissingTest()
    {
        conditions_.image.setState(boot::BootImageState::PendingVerify);
        recovery_.slots.setContent(kSecondSlot, boot::SlotContent::Empty);
        network_.stack.failStart();
    }

    /// Ticks the confirm task once a second over the given ticks.
    // uses-cert: stamp GOLD B66B-15DE-08C7-D1D8
    static void run(boot::Application& app, std::size_t from, std::size_t to)
    {
        for (std::size_t tick = from; tick < to; ++tick) {
            static_cast<void>(app.confirmTick(
                at(boot::kConfirmPoll * static_cast<std::int64_t>(tick))));
        }
    }

    /// What the self-test says with the stack down: no network check runs.
    // uses-cert: stamp GOLD 2A53-9000-30A8-C76A
    void reportNetworkChecksNotRun()
    {
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(CheckId::Wifi, CheckResult::NotRun);
        report.record(CheckId::HttpLoopback, CheckResult::NotRun);
        selfTest_.setReport(report);
    }

    /// Writes to what the board keeps in NVS, so far.
    // uses-cert: stamp GOLD 42D9-3C48-B0A9-64EA
    [[nodiscard]] std::size_t nvsWrites() const
    {
        std::size_t notes = 0;
        for (const std::string& call : log_.calls()) {
            notes += call.starts_with("note.record.") ? 1 : 0;
        }
        return notes + guarding_.history.writes()
               + recovery_.brownouts.log.writes()
               + conditions_.consent.writes();
    }
};

}  // namespace

/// The boot goes on, the stack is retried and health says why.
// uses-cert: stamp GOLD 1328-FB1C-1284-54DF
TEST_F(SafeMissingTest, TheBootGoesOnAndTheStackIsRetried)
{
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, StartOutcome::Continued);
    EXPECT_EQ(network_.stackStatus.get(), NetworkStackStatus::Retrying);
    EXPECT_EQ(recovery_.safeReturn.get(), SafeReturnStatus::SafeMissing);
    run(app, 0, boot_test::kHalfHourTicks);
    EXPECT_GT(log_.countOf("stack.start"), 2U);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// A state that cannot be told is taken as on trial here too.
// uses-cert: stamp GOLD 2A51-4506-89D1-4157
TEST_F(SafeMissingTest, AnOtherImageStateStaysAndRetries)
{
    conditions_.image.setState(boot::BootImageState::Other);
    auto app = application();
    static_cast<void>(app.startOrder());
    run(app, 0, boot_test::kHalfHourTicks);
    EXPECT_GT(log_.countOf("stack.start"), 2U);
    EXPECT_EQ(recovery_.safeReturn.get(), SafeReturnStatus::SafeMissing);
}

/// The same delays as for a confirmed image.
// uses-cert: stamp GOLD DEA2-B112-3943-9664
TEST_F(SafeMissingTest, TheRetryWaitsItsDelay)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(app.confirmTick(at(boot_test::kFailureSeenMs)));
    static_cast<void>(app.confirmTick(
        at(boot_test::kFailureSeenMs + boot_test::kJustUnderRetryMs)));
    EXPECT_EQ(log_.countOf("stack.start"), 1U);
    static_cast<void>(app.confirmTick(at(kFirstRetry)));
    EXPECT_EQ(log_.countOf("stack.start"), 2U);
    EXPECT_EQ(network_.stackStatus.attempts().value(), 2U);
}

/// Once the stack is up the trial goes on and the word goes away.
// uses-cert: stamp GOLD 33D5-6109-6D9E-78F7
TEST_F(SafeMissingTest, AStackThatComesBackClearsSafeMissing)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(app.confirmTick(at(boot_test::kFailureSeenMs)));
    network_.stack.healStart();
    static_cast<void>(app.confirmTick(at(kFirstRetry)));
    EXPECT_EQ(network_.stackStatus.get(), NetworkStackStatus::Started);
    EXPECT_EQ(recovery_.safeReturn.get(), SafeReturnStatus::NotFailed);
    EXPECT_EQ(log_.countOf("wifiTask.start"), 1U);
}

/// The attempts write nothing: after the stable boot, half the time and
/// several attempts later, the writes are the same.
// uses-cert: stamp GOLD CD8D-7409-DFB0-B053
TEST_F(SafeMissingTest, TheAttemptsWriteNothingToNvs)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    const std::size_t atStart = nvsWrites();
    run(app, 0, boot_test::kQuarterHourTicks);
    const std::size_t stable = nvsWrites();
    const std::size_t attempts = log_.countOf("stack.start");
    run(app, boot_test::kQuarterHourTicks, boot_test::kHalfHourTicks);
    EXPECT_GT(log_.countOf("stack.start"), attempts + 1);
    EXPECT_EQ(nvsWrites(), stable);
    EXPECT_LE(stable, atStart + 1);
    EXPECT_FALSE(conditions_.switchNote.held.has_value());
}

/// Past the hour, with the consent and every other check: no confirmation.
// uses-cert: stamp GOLD 24AA-C02F-9F98-75D5
TEST_F(SafeMissingTest, WithoutTheNetworkChecksNothingIsConfirmed)
{
    reportNetworkChecksNotRun();
    auto app = application();
    static_cast<void>(app.startOrder());
    run(app, 0, boot_test::kPastTheHourTicks);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    EXPECT_EQ(log_.countOf("control.reject"), 0U);
}

/// The same board with the stack up is confirmed: the hour, the consent and
/// the stable boot are all there.
// uses-cert: stamp GOLD 7C18-077D-3456-3E7A
TEST_F(SafeMissingTest, TheSameBoardWithTheStackUpIsConfirmed)
{
    network_.stack.healStart();
    auto app = application();
    static_cast<void>(app.startOrder());
    run(app, 0, boot_test::kPastTheHourTicks);
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

/// The rule of the safe slot is as before: once the self-test fails it, the
/// image on trial is rejected.
// uses-cert: stamp GOLD C7FA-1CEC-CB12-38A9
TEST_F(SafeMissingTest, AFailedSafeSlotCheckStillRejectsTheImage)
{
    boot::SelfTestReport report = fixtures::passedReport();
    report.record(CheckId::SafeSlotPresent, CheckResult::Failed);
    selfTest_.setReport(report);
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(app.confirmTick(at(boot_test::kFailureSeenMs)));
    EXPECT_EQ(log_.countOf("control.reject"), 1U);
}

/// With the stack up, a server that fails on trial is left to the self-test:
/// nothing is retried and no word is published.
// uses-cert: stamp GOLD E49A-8D17-3071-16A0
TEST_F(SafeMissingTest, AServerThatFailsAloneIsNotRetried)
{
    network_.stack.healStart();
    network_.http.failStart();
    auto app = application();
    static_cast<void>(app.startOrder());
    run(app, 0, boot_test::kHalfHourTicks);
    EXPECT_EQ(log_.countOf("http.start"), 1U);
    EXPECT_EQ(network_.stackStatus.get(), NetworkStackStatus::Started);
    EXPECT_EQ(recovery_.safeReturn.get(), SafeReturnStatus::NotFailed);
}
