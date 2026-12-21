// uses-cert: stamp-file GOLD 4675-51BA-FE30-60C2
/// @file
/// Host tests of the growing and capped delay between Wi-Fi reconnections.

#include <bit>
#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "boot/reconnect_policy.hpp"
#include "boot/wifi_constants.hpp"

namespace {

/// Failures in a row long enough to reach the cap and stay there: each
/// failure at least doubles the wait, so as many failures as the cap has
/// bits are always enough.
constexpr std::size_t kLongOutageFailures =
    static_cast<std::size_t>(std::bit_width(boot::kReconnectMaxDelayMs));

}  // namespace

/// The first attempt waits the base delay.
// uses-cert: stamp GOLD 823B-D6D5-407D-2C05
TEST(ReconnectPolicy, FirstDelayIsTheBaseDelay)
{
    const boot::ReconnectPolicy policy;
    EXPECT_EQ(policy.nextDelayMs(), boot::kReconnectBaseDelayMs);
}

/// One failure makes the next wait grow by the growth factor.
// uses-cert: stamp GOLD 416C-E378-1921-89C9
TEST(ReconnectPolicy, OneFailureGrowsTheDelayByTheFactor)
{
    boot::ReconnectPolicy policy;
    policy.recordFailure();
    EXPECT_EQ(policy.nextDelayMs(),
              boot::kReconnectBaseDelayMs * boot::kReconnectGrowthFactor);
}

/// Asking for the delay changes nothing: the next wait is the same.
// uses-cert: stamp GOLD 6BEC-A0A8-1465-045C
TEST(ReconnectPolicy, QueryingTheDelayDoesNotChangeIt)
{
    boot::ReconnectPolicy policy;
    policy.recordFailure();
    const std::uint32_t first = policy.nextDelayMs();
    EXPECT_EQ(policy.nextDelayMs(), first);
}

/// Waits never shrink while the failures continue, and stop at the cap.
// uses-cert: stamp GOLD CA06-4F5E-F9ED-648F
TEST(ReconnectPolicy, DelayGrowsMonotonicallyAndStopsAtTheCap)
{
    boot::ReconnectPolicy policy;
    std::uint32_t previous = policy.nextDelayMs();
    for (std::size_t failure = 0; failure < kLongOutageFailures; ++failure) {
        policy.recordFailure();
        EXPECT_GE(policy.nextDelayMs(), previous);
        EXPECT_LE(policy.nextDelayMs(), boot::kReconnectMaxDelayMs);
        previous = policy.nextDelayMs();
    }
    EXPECT_EQ(policy.nextDelayMs(), boot::kReconnectMaxDelayMs);
}

/// A successful connection restarts the waits from the base delay.
// uses-cert: stamp GOLD B417-B75C-7456-D78A
TEST(ReconnectPolicy, SuccessRestartsFromTheBaseDelay)
{
    boot::ReconnectPolicy policy;
    for (std::size_t failure = 0; failure < kLongOutageFailures; ++failure) {
        policy.recordFailure();
    }
    policy.recordSuccess();
    EXPECT_EQ(policy.nextDelayMs(), boot::kReconnectBaseDelayMs);
}

/// A success before any failure changes nothing.
// uses-cert: stamp GOLD 2527-9FE9-8549-A6EB
TEST(ReconnectPolicy, SuccessWithoutFailureKeepsTheBaseDelay)
{
    boot::ReconnectPolicy policy;
    policy.recordSuccess();
    EXPECT_EQ(policy.nextDelayMs(), boot::kReconnectBaseDelayMs);
}

/// The first retry waits longer than a Wi-Fi scan lasts, so that a retry never
/// restarts a scan that is still running.
// uses-cert: stamp GOLD 320F-368A-2B7D-C630
TEST(ReconnectPolicy, BaseDelayOutlastsAScan)
{
    EXPECT_GT(boot::kReconnectBaseDelayMs, boot::kWifiScanDurationMs);
}
