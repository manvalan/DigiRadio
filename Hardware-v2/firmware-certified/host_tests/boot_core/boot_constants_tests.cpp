// uses-cert: stamp-file GOLD 3B57-09F5-D5DE-E344
/// @file
/// Host tests of the relations between the boot constants.

#include <cstddef>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/http_constants.hpp"
#include "boot/partition_constants.hpp"
#include "boot/safe_marker_constants.hpp"

static_assert(boot::kRecoveryHoldMs < boot::kRecoveryWindowMs,
              "the hold must fit inside the recovery window");
static_assert(boot::kButtonPollMs < boot::kRecoveryHoldMs,
              "the button must be sampled more than once during the hold");
static_assert(boot::kScanChunkBytes > boot::kSafeMarkerLength,
              "a block must be able to hold a whole marker");
static_assert(boot::kScanLimitBytes > boot::kScanChunkBytes,
              "the scan limit must span several blocks");
static_assert(boot::kConfirmPollMs < boot::kStabilityWindowMs,
              "the confirm task must look more than once per window");
static_assert(boot::kHeartbeatTimeoutMs > boot::kConfirmPollMs,
              "a heartbeat must be allowed to miss one confirm poll");

// uses-cert: stamp GOLD 1630-7ADC-0201-406F
TEST(BootConstants, RecoveryHoldFitsInsideItsWindow)
{
    EXPECT_LT(boot::kRecoveryHoldMs, boot::kRecoveryWindowMs);
}

// uses-cert: stamp GOLD 3D1C-5356-EB60-6F72
TEST(BootConstants, StabilityWindowIsNotBelowTheApprovedValue)
{
    EXPECT_GE(boot::kStabilityWindowMs, boot::kMinimumStabilityWindowMs);
}

// uses-cert: stamp GOLD 2FD2-3351-69A4-A7B6
TEST(BootConstants, StabilityWindowsAreTheApprovedTenMinutes)
{
    EXPECT_EQ(boot::kStabilityWindowMs, boot::kApprovedStabilityWindowMs);
    EXPECT_EQ(boot::kMinimumStabilityWindowMs,
              boot::kApprovedStabilityWindowMs);
}

// uses-cert: stamp GOLD 65E3-4165-B969-77B3
TEST(SafeMarkerConstants, TheScanCoversTheWholeSlot)
{
    EXPECT_EQ(boot::kScanLimitBytes, boot::kOtaSlotCapacityBytes);
}

// uses-cert: stamp GOLD CA33-1BD8-0AAC-9D3E
TEST(SafeMarkerConstants, TailIsOneByteShorterThanTheMarker)
{
    EXPECT_EQ(boot::kSafeMarkerTailLength + 1, boot::kSafeMarkerLength);
}

// uses-cert: stamp GOLD C38E-2391-801E-0146
TEST(SafeMarkerConstants, MarkerLengthIsTheEncodedArraySize)
{
    EXPECT_EQ(boot::kSafeMarkerLength, boot::kSafeMarkerXor.size());
}

// uses-cert: stamp GOLD 1BA3-9B85-87C8-EA13
TEST(HttpConstants, EndpointPathsAreAbsolute)
{
    EXPECT_EQ(boot::kHealthPath[0], '/');
    EXPECT_EQ(boot::kOtaPath[0], '/');
    EXPECT_EQ(boot::kRecoveryPath[0], '/');
}

// uses-cert: stamp GOLD B344-90BB-70A7-DC02
TEST(BootConstants, RecheckIsSlowerThanTheConfirmPoll)
{
    EXPECT_GE(boot::kRecheckPeriodMs, boot::kConfirmPollMs);
}
