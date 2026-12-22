// uses-cert: stamp-file GOLD EAB3-BD5E-C793-3356
/// @file
/// Host tests of the relations between the boot constants.

#include <cstddef>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/http_constants.hpp"
#include "boot/partition_constants.hpp"
#include "boot/safe_marker_constants.hpp"

static_assert(boot::kRecoveryHold < boot::kRecoveryWindow,
              "the hold must fit inside the recovery window");
static_assert(boot::kButtonPoll < boot::kRecoveryHold,
              "the button must be sampled more than once during the hold");
static_assert(boot::kScanChunkBytes > boot::kSafeMarkerLength,
              "a block must be able to hold a whole marker");
static_assert(boot::kScanLimitBytes > boot::kScanChunkBytes,
              "the scan limit must span several blocks");
static_assert(boot::kConfirmPoll < boot::kStabilityWindow,
              "the confirm task must look more than once per window");
static_assert(boot::kHeartbeatTimeout > boot::kConfirmPoll,
              "a heartbeat must be allowed to miss one confirm poll");

// uses-cert: stamp GOLD 9322-6B56-E6E5-317C
TEST(BootConstants, RecoveryHoldFitsInsideItsWindow)
{
    EXPECT_LT(boot::kRecoveryHold, boot::kRecoveryWindow);
}

// uses-cert: stamp GOLD 9A48-575A-A840-877E
TEST(BootConstants, StabilityWindowIsNotBelowTheApprovedValue)
{
    EXPECT_GE(boot::kStabilityWindow, boot::kMinimumStabilityWindow);
}

// uses-cert: stamp GOLD BA04-4D4A-1DC9-05A1
TEST(BootConstants, StabilityWindowsAreTheApprovedTenMinutes)
{
    EXPECT_EQ(boot::kStabilityWindow, boot::kApprovedStabilityWindow);
    EXPECT_EQ(boot::kMinimumStabilityWindow,
              boot::kApprovedStabilityWindow);
}

// uses-cert: stamp GOLD 1DDA-DC38-1A2C-FDB5
TEST(SafeMarkerConstants, TheScanCoversTheWholeSlot)
{
    EXPECT_EQ(boot::kScanLimitBytes,
              static_cast<std::size_t>(boot::kOtaSlotCapacityBytes.value()));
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

// uses-cert: stamp GOLD E163-D1E0-469D-F9C2
TEST(BootConstants, RecheckIsSlowerThanTheConfirmPoll)
{
    EXPECT_GE(boot::kRecheckPeriod, boot::kConfirmPoll);
}
