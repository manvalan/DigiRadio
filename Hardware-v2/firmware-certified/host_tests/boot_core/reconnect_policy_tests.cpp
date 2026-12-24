// uses-cert: stamp-file GOLD D0A8-AF6B-A407-1499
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
// uses-cert: stamp GOLD B9AC-69C1-4827-6F0B
TEST(ReconnectPolicy, FirstDelayIsTheBaseDelay)
{
    const boot::ReconnectPolicy policy;
    EXPECT_EQ(policy.nextDelay(), boot::kReconnectBaseDelay);
}

/// One failure makes the next wait grow by the growth factor.
// uses-cert: stamp GOLD 76B9-65E6-0F90-E4B7
TEST(ReconnectPolicy, OneFailureGrowsTheDelayByTheFactor)
{
    boot::ReconnectPolicy policy;
    policy.recordFailure();
    EXPECT_EQ(policy.nextDelay(),
              boot::kReconnectBaseDelay * boot::kReconnectGrowthFactor);
}

/// Asking for the delay changes nothing: the next wait is the same.
// uses-cert: stamp GOLD BD9D-4E1B-58F1-12F2
TEST(ReconnectPolicy, QueryingTheDelayDoesNotChangeIt)
{
    boot::ReconnectPolicy policy;
    policy.recordFailure();
    const core::Delay<core::ms> first = policy.nextDelay();
    EXPECT_EQ(policy.nextDelay(), first);
}

/// Waits never shrink while the failures continue, and stop at the cap.
// uses-cert: stamp GOLD 0CBD-4F42-B50A-9E38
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
// uses-cert: stamp GOLD 741E-49CA-46DD-A9A7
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
// uses-cert: stamp GOLD 7859-937E-D167-273E
TEST(ReconnectPolicy, SuccessWithoutFailureKeepsTheBaseDelay)
{
    boot::ReconnectPolicy policy;
    policy.recordSuccess();
    EXPECT_EQ(policy.nextDelay(), boot::kReconnectBaseDelay);
}

/// The first retry waits longer than a Wi-Fi scan lasts, so that a retry never
/// restarts a scan that is still running.
// uses-cert: stamp GOLD 1D68-CF46-421C-8077
TEST(ReconnectPolicy, BaseDelayOutlastsAScan)
{
    EXPECT_GT(boot::kReconnectBaseDelay, boot::kWifiScanDuration);
}
