// uses-cert: stamp-file GOLD E48D-D463-FDBF-9E80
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

// uses-cert: stamp GOLD 4A63-2D2C-2924-C963
TEST(BootConstants, RecoveryHoldIsTenSeconds)
{
    EXPECT_EQ(boot::kRecoveryHold, boot_test::kExpectedHold);
    EXPECT_EQ(boot::kRecoveryWindow, boot_test::kExpectedWindow);
}

// uses-cert: stamp GOLD 3E53-2662-02EF-03DD
TEST(BootConstants, TheConfirmWindowIsOneHour)
{
    EXPECT_EQ(boot::kConfirmAnalogWindow, boot_test::kOneHour);
}

// uses-cert: stamp GOLD EA32-4A6F-41ED-A1B0
TEST(BootConstants, TheSafeSlotKeepsItsTenMinutes)
{
    EXPECT_EQ(boot::kSafeSlotGrace, boot_test::kTenMinutesMs);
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
