// uses-cert: stamp-file GOLD 9E25-1A58-F571-0E8B
/// @file
/// Host tests of the retries of the network start: the verdict by trust, the
/// delay that doubles and saturates, the count and the instant due.

#include <cstddef>

#include <gtest/gtest.h>

#include "boot/stack_retry_policy.hpp"
#include "../instant_at.hpp"
#include "test_constants.hpp"

namespace {

using boot::ImageTrust;
using boot::StackVerdict;
using test_time::at;

/// Whether the retry scheduled at the instant waits exactly that long.
// uses-cert: stamp GOLD 7B37-9015-6BB0-33F6
void expectWait(boot::StackRetryPolicy& policy, core::Delay<core::ms> from,
                core::Delay<core::ms> wait)
{
    policy.schedule(at(from));
    EXPECT_FALSE(policy.due(at(from + wait - core::Delay<core::ms>{1})));
    EXPECT_TRUE(policy.due(at(from + wait)));
}

}  // namespace

/// Nothing failed: nothing to do.
// uses-cert: stamp GOLD C038-C8C7-90B3-F163
TEST(StackRetryPolicyTest, StartsAsStarted)
{
    const boot::StackRetryPolicy policy;
    EXPECT_EQ(policy.verdict(), StackVerdict::Started);
    EXPECT_EQ(policy.attempts().value(), 0U);
}

/// An image on trial leaves for the safe image.
// uses-cert: stamp GOLD C211-AD30-F59E-EA4A
TEST(StackRetryPolicyTest, OnTrialFailureGoesToSafe)
{
    boot::StackRetryPolicy policy;
    policy.onFailure(ImageTrust::OnTrial);
    EXPECT_EQ(policy.verdict(), StackVerdict::GoToSafe);
}

/// With no safe image to leave for, a GoToSafe retries after the delay it
/// already had, and counts nothing more.
// uses-cert: stamp GOLD 536C-6FA9-93DA-8E40
TEST(StackRetryPolicyTest, WithoutSafeAGoToSafeRetries)
{
    boot::StackRetryPolicy policy;
    policy.onFailure(ImageTrust::OnTrial);
    policy.stayWithoutSafe();
    EXPECT_EQ(policy.verdict(), StackVerdict::RetryLater);
    EXPECT_EQ(policy.attempts().value(), 1U);
    expectWait(policy, boot_test::kFailureSeenMs, boot_test::kRetryDueMs);
}

/// Where nothing failed there is nothing to retry.
// uses-cert: stamp GOLD B6D9-B93A-B648-4DD3
TEST(StackRetryPolicyTest, WithoutSafeAStartedStackStaysStarted)
{
    boot::StackRetryPolicy policy;
    policy.stayWithoutSafe();
    EXPECT_EQ(policy.verdict(), StackVerdict::Started);
}

/// A confirmed image stays and waits the first delay.
// uses-cert: stamp GOLD 9E13-12C0-A88C-C6D6
TEST(StackRetryPolicyTest, ConfirmedFailureRetriesAfterFirstDelay)
{
    boot::StackRetryPolicy policy;
    policy.onFailure(ImageTrust::Confirmed);
    EXPECT_EQ(policy.verdict(), StackVerdict::RetryLater);
    EXPECT_EQ(policy.attempts().value(), 1U);
    expectWait(policy, boot_test::kFailureSeenMs, boot_test::kRetryDueMs);
}

/// The wait doubles at each failure and stops growing.
// uses-cert: stamp GOLD 9EA3-95E9-D9D0-68DE
TEST(StackRetryPolicyTest, DelayDoublesAndSaturates)
{
    boot::StackRetryPolicy policy;
    for (const core::Delay<core::ms> wait : boot_test::kRetryWaits) {
        policy.onFailure(ImageTrust::Confirmed);
        expectWait(policy, boot_test::kFailureSeenMs, wait);
    }
}

/// The count stops at its largest value instead of wrapping.
// uses-cert: stamp GOLD CD4E-CBAC-FEC6-85BA
TEST(StackRetryPolicyTest, AttemptsSaturate)
{
    boot::StackRetryPolicy policy;
    for (std::size_t i = 0; i < boot_test::kFailuresPastFull; ++i) {
        policy.onFailure(ImageTrust::Confirmed);
    }
    EXPECT_EQ(policy.attempts().value(), boot_test::kFullAttempts);
}

/// A success forgets the delay, not the count.
// uses-cert: stamp GOLD 2CCE-7B1D-93C7-449F
TEST(StackRetryPolicyTest, SuccessResetsDelay)
{
    boot::StackRetryPolicy policy;
    policy.onFailure(ImageTrust::Confirmed);
    policy.onFailure(ImageTrust::Confirmed);
    policy.onSuccess();
    EXPECT_EQ(policy.verdict(), StackVerdict::Started);
    EXPECT_EQ(policy.attempts().value(), 2U);
    policy.onFailure(ImageTrust::Confirmed);
    expectWait(policy, boot_test::kFailureSeenMs, boot_test::kRetryDueMs);
}

/// Without a scheduled instant nothing is due.
// uses-cert: stamp GOLD 9986-8565-CF90-7C1E
TEST(StackRetryPolicyTest, NotDueUntilScheduled)
{
    boot::StackRetryPolicy policy;
    policy.onFailure(ImageTrust::Confirmed);
    EXPECT_FALSE(policy.due(at(boot_test::kOneHourMs)));
}

/// One millisecond short of the instant is too early.
// uses-cert: stamp GOLD 0D8E-9132-7427-AC6B
TEST(StackRetryPolicyTest, NotDueBeforeTheInstant)
{
    boot::StackRetryPolicy policy;
    policy.onFailure(ImageTrust::Confirmed);
    policy.schedule(at(core::Delay<core::ms>{0}));
    EXPECT_FALSE(policy.due(at(boot_test::kJustUnderRetryMs)));
}

/// The instant itself is due.
// uses-cert: stamp GOLD ACD6-FDE6-8D16-E6A8
TEST(StackRetryPolicyTest, DueAtTheInstant)
{
    boot::StackRetryPolicy policy;
    policy.onFailure(ImageTrust::Confirmed);
    policy.schedule(at(core::Delay<core::ms>{0}));
    EXPECT_TRUE(policy.due(at(boot_test::kRetryDueMs)));
}

/// Scheduling again does not push the instant further.
// uses-cert: stamp GOLD 78F2-7580-1506-4654
TEST(StackRetryPolicyTest, ASecondScheduleKeepsTheInstant)
{
    boot::StackRetryPolicy policy;
    policy.onFailure(ImageTrust::Confirmed);
    policy.schedule(at(core::Delay<core::ms>{0}));
    policy.schedule(at(boot_test::kRetryDueMs));
    EXPECT_TRUE(policy.due(at(boot_test::kRetryDueMs)));
}
