// uses-cert: stamp-file GOLD E729-13E2-05B1-0863
/// @file
/// Host tests of the peripherals added to the boot self-test, judged by the
/// real confirm policy.

#include <gtest/gtest.h>

#include "boot/boot_confirm_policy.hpp"
#include "boot/boot_constants.hpp"
#include "diag/self_test_with_peripherals.hpp"
#include "diag_fakes.hpp"
#include "self_test_fixtures.hpp"

namespace {

using diag::Outcome;

/// The chapter 1 self-test: its six checks pass, the peripherals are unset.
// uses-cert: stamp GOLD D0E3-14F9-0D83-7631
class FakeSelfTest final : public boot::ISelfTestSource {
public:
    /// Report the next read returns.
    boot::SelfTestReport stored = sixPassed();
    /// Number of rechecks so far.
    int rechecks = 0;

    // uses-cert: stamp GOLD 81EF-56A6-6A30-225F
    [[nodiscard]] boot::SelfTestReport report() const override
    {
        return stored;
    }

    // uses-cert: stamp GOLD 398D-DD69-DBC3-549B
    void recheck() override { ++rechecks; }

private:
    // uses-cert: stamp GOLD AF14-B184-B869-8A6F
    static boot::SelfTestReport sixPassed()
    {
        boot::SelfTestReport report = fixtures::passedReport();
        report.record(boot::CheckId::Peripherals, boot::CheckResult::NotRun);
        return report;
    }
};

/// What the product policy decides on a healthy, mature board.
// uses-cert: stamp GOLD A0A6-D43F-56D5-401C
boot::ConfirmDecision decisionFor(const diag::DiagRegistry& registry)
{
    FakeSelfTest inner;
    const diag::SelfTestWithPeripherals source{inner, registry};
    const boot::BootConfirmPolicy policy{boot::kStabilityWindowMs};
    const boot::HealthSnapshot mature{
        .uptimeMs = boot::kStabilityWindowMs,
        .wifiConnected = true,
        .httpResponding = true,
        .taskStuck = false,
        .historyWrite = boot::HistoryHealth::Ok};
    return policy.evaluate(mature, source.report());
}

}  // namespace

// uses-cert: stamp GOLD B345-58CA-43B7-2E25
TEST(SelfTestWithPeripherals, EmptyRegistryIsNeverConfirmed)
{
    const diag::DiagRegistry registry;
    EXPECT_EQ(decisionFor(registry), boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD 6861-B20D-8A87-08F2
TEST(SelfTestWithPeripherals, OneMissingCheckIsNotConfirmed)
{
    const diag_test::FilledRegistry filled{0};
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Wait);
}

/// A failed peripheral waits and does not reject.
// uses-cert: stamp GOLD FA2B-7272-76AB-0400
TEST(SelfTestWithPeripherals, AFailedPeripheralHoldsTheConfirm)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().outcome = Outcome::Failed;
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Wait);
}

// uses-cert: stamp GOLD B37B-3C96-DB2D-5984
TEST(SelfTestWithPeripherals, AllPassedIsConfirmed)
{
    const diag_test::FilledRegistry filled;
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Confirm);
}

// uses-cert: stamp GOLD C2CF-77DC-A521-2F28
TEST(SelfTestWithPeripherals, OutcomesMapToConfirmResults)
{
    constexpr auto kAll = diag::Registrations::AllAccepted;
    EXPECT_EQ(diag::confirmResultOf(Outcome::Passed, kAll),
              boot::CheckResult::Passed);
    EXPECT_EQ(diag::confirmResultOf(Outcome::NotRun, kAll),
              boot::CheckResult::NotRun);
    EXPECT_EQ(diag::confirmResultOf(Outcome::Failed, kAll),
              boot::CheckResult::NotRun);
}

// uses-cert: stamp GOLD 03AF-5363-BB13-7522
TEST(SelfTestWithPeripherals, ARefusedRegistrationIsToldAsFailed)
{
    for (const auto outcome :
         {Outcome::Passed, Outcome::NotRun, Outcome::Failed}) {
        EXPECT_EQ(diag::confirmResultOf(outcome,
                                        diag::Registrations::Refused),
                  boot::CheckResult::Failed);
    }
}

// uses-cert: stamp GOLD B5A0-19A4-8BED-C106
TEST(SelfTestWithPeripherals, KeepsTheInnerChecksAndLeavesTheSource)
{
    FakeSelfTest inner;
    inner.stored.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    const diag_test::FilledRegistry filled;
    const diag::SelfTestWithPeripherals source{inner, filled.registry};
    EXPECT_EQ(source.report().result(boot::CheckId::Wifi),
              boot::CheckResult::Failed);
    EXPECT_EQ(inner.stored.result(boot::CheckId::Peripherals),
              boot::CheckResult::NotRun);
    EXPECT_EQ(inner.rechecks, 0);
}

// uses-cert: stamp GOLD 78E6-DBAF-28C9-23A5
TEST(SelfTestWithPeripherals, RecheckGoesToTheInnerSource)
{
    FakeSelfTest inner;
    const diag::DiagRegistry registry;
    diag::SelfTestWithPeripherals source{inner, registry};
    source.recheck();
    EXPECT_EQ(inner.rechecks, 1);
}

// uses-cert: stamp GOLD C1DB-8B84-68AD-E421
TEST(SelfTestWithPeripherals, ARefusedRegistrationRejectsTheImage)
{
    diag_test::FilledRegistry filled;
    const diag_test::FakeCheck other;
    ASSERT_FALSE(filled.registry.add(diag::PeripheralCheck::Dsp, other));
    EXPECT_EQ(decisionFor(filled.registry), boot::ConfirmDecision::Reject);
}
