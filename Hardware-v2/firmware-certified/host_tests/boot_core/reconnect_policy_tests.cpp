// uses-cert: stamp-file GOLD 4EAA-240F-02E2-6692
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
    static_cast<std::size_t>(std::bit_width(static_cast<std::uint64_t>(
        boot::kReconnectMaxDelay.value())));

}  // namespace

/// The first attempt waits the base delay.
// uses-cert: stamp GOLD 9279-147D-2BB7-7EB9
TEST(ReconnectPolicy, FirstDelayIsTheBaseDelay)
{
    const boot::ReconnectPolicy policy;
    EXPECT_EQ(policy.nextDelay(), boot::kReconnectBaseDelay);
}

/// One failure makes the next wait grow by the growth factor.
// uses-cert: stamp GOLD 5FBA-A208-F9D3-8C20
TEST(ReconnectPolicy, OneFailureGrowsTheDelayByTheFactor)
{
    boot::ReconnectPolicy policy;
    policy.recordFailure();
    EXPECT_EQ(policy.nextDelay(),
              boot::kReconnectBaseDelay * boot::kReconnectGrowthFactor);
}

/// Asking for the delay changes nothing: the next wait is the same.
// uses-cert: stamp GOLD C6BF-E18A-BEA4-3CF4
TEST(ReconnectPolicy, QueryingTheDelayDoesNotChangeIt)
{
    boot::ReconnectPolicy policy;
    policy.recordFailure();
    const core::Delay<core::ms> first = policy.nextDelay();
    EXPECT_EQ(policy.nextDelay(), first);
}

/// Waits never shrink while the failures continue, and stop at the cap.
// uses-cert: stamp GOLD C00A-0812-38FF-2819
TEST(ReconnectPolicy, DelayGrowsMonotonicallyAndStopsAtTheCap)
{
    boot::ReconnectPolicy policy;
    core::Delay<core::ms> previous = policy.nextDelay();
    for (std::size_t failure = 0; failure < kLongOutageFailures; ++failure) {
        policy.recordFailure();
        EXPECT_GE(policy.nextDelay(), previous);
        EXPECT_LE(policy.nextDelay(), boot::kReconnectMaxDelay);
        previous = policy.nextDelay();
    }
    EXPECT_EQ(policy.nextDelay(), boot::kReconnectMaxDelay);
}

/// A successful connection restarts the waits from the base delay.
// uses-cert: stamp GOLD F314-EBA7-748E-0D66
TEST(ReconnectPolicy, SuccessRestartsFromTheBaseDelay)
{
    boot::ReconnectPolicy policy;
    for (std::size_t failure = 0; failure < kLongOutageFailures; ++failure) {
        policy.recordFailure();
    }
    policy.recordSuccess();
    EXPECT_EQ(policy.nextDelay(), boot::kReconnectBaseDelay);
}

/// A success before any failure changes nothing.
// uses-cert: stamp GOLD 1CE1-1769-D26C-2E8A
TEST(ReconnectPolicy, SuccessWithoutFailureKeepsTheBaseDelay)
{
    boot::ReconnectPolicy policy;
    policy.recordSuccess();
    EXPECT_EQ(policy.nextDelay(), boot::kReconnectBaseDelay);
}

/// The first retry waits longer than a Wi-Fi scan lasts, so that a retry never
/// restarts a scan that is still running.
// uses-cert: stamp GOLD F59A-94D9-918C-8E86
TEST(ReconnectPolicy, BaseDelayOutlastsAScan)
{
    EXPECT_GT(boot::kReconnectBaseDelay, boot::kWifiScanDuration);
}
