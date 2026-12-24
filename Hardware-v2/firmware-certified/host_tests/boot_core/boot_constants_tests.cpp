// uses-cert: stamp-file GOLD A413-D587-924E-8089
/// @file
/// Host tests of the relations between the boot constants.

#include <cstddef>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "test_constants.hpp"
#include "boot/http_constants.hpp"
#include "boot/partition_constants.hpp"
#include "boot/safe_marker_constants.hpp"

static_assert(boot::kRecoverySamplingLimit
                  == boot::kRecoveryWindow + boot::kRecoveryHold,
              "the sampling must end at the window plus the hold");
static_assert(boot::kButtonPoll < boot::kRecoveryHold,
              "the button must be sampled more than once during the hold");
static_assert(boot::kScanChunkBytes > boot::kSafeMarkerLength,
              "a block must be able to hold a whole marker");
static_assert(boot::kScanLimitBytes > boot::kScanChunkBytes,
              "the scan limit must span several blocks");
static_assert(boot::kConfirmPoll < boot::kSafeSlotGrace,
              "the confirm task must look more than once per window");
/// The silence allowed by the approved plan of the services.
static_assert(boot::kHeartbeatTimeout == boot_test::kPlannedSilence);

static_assert(boot::kHeartbeatTimeout > boot::kConfirmPoll,
              "a heartbeat must be allowed to miss one confirm poll");

// uses-cert: stamp GOLD DE99-91BD-2EB4-0FCB
TEST(BootConstants, RecoveryHoldIsTenSeconds)
{
    EXPECT_EQ(boot::kRecoveryHold, boot_test::kExpectedHold);
    EXPECT_EQ(boot::kRecoveryWindow, boot_test::kExpectedWindow);
}

// uses-cert: stamp GOLD 03B6-A819-AC3E-DF9C
TEST(BootConstants, TheConfirmWindowIsOneHour)
{
    EXPECT_EQ(boot::kConfirmAnalogWindow, boot_test::kOneHour);
}

// uses-cert: stamp GOLD 4B91-AA10-09DD-110A
TEST(BootConstants, TheSafeSlotKeepsItsTenMinutes)
{
    EXPECT_EQ(boot::kSafeSlotGrace, boot_test::kTenMinutesMs);
}

// uses-cert: stamp GOLD 4D93-FC8F-A776-6CB9
TEST(SafeMarkerConstants, TheScanCoversTheWholeSlot)
{
    EXPECT_EQ(boot::kScanLimitBytes,
              static_cast<std::size_t>(boot::kOtaSlotCapacityBytes.value()));
}

// uses-cert: stamp GOLD 3500-BC43-2439-B80A
TEST(SafeMarkerConstants, TailIsOneByteShorterThanTheMarker)
{
    EXPECT_EQ(boot::kSafeMarkerTailLength + 1, boot::kSafeMarkerLength);
}

// uses-cert: stamp GOLD D9E6-3F64-9FDF-ABE6
TEST(SafeMarkerConstants, MarkerLengthIsTheEncodedArraySize)
{
    EXPECT_EQ(boot::kSafeMarkerLength, boot::kSafeMarkerXor.size());
}

// uses-cert: stamp GOLD A3F3-2015-44D5-C96F
TEST(HttpConstants, EndpointPathsAreAbsolute)
{
    EXPECT_EQ(boot::kHealthPath[0], '/');
    EXPECT_EQ(boot::kOtaPath[0], '/');
    EXPECT_EQ(boot::kRecoveryPath[0], '/');
}

// uses-cert: stamp GOLD 784A-27BE-B0BD-3DBE
TEST(BootConstants, RecheckIsSlowerThanTheConfirmPoll)
{
    EXPECT_GE(boot::kRecheckPeriod, boot::kConfirmPoll);
}
