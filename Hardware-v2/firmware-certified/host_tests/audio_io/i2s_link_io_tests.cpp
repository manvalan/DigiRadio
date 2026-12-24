// uses-cert: stamp-file GOLD 3118-D46E-72BE-96DC
/// @file
/// Host tests of the reads and writes of the I2S link.

#include <array>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "aio/i2s_link.hpp"
#include "audio_io_test_constants.hpp"
#include "i2s_link_rig.hpp"

namespace {

using aio::I2sError;
using aio_test::LinkRig;
using Frames = std::array<aio::PcmFrame, aio_test::kBufferFrames>;

/// Cuts the analog supply and raises it again, with no start() in between.
// uses-cert: stamp GOLD C44E-AE47-FB9D-2CE1
void powerCycle(LinkRig& rig)
{
    rig.conditions.running = false;
    rig.conditions.epoch = rig.conditions.epoch.next();
    rig.conditions.running = true;
}

/// Expects a write and a read refused without reaching the driver.
// uses-cert: stamp GOLD 71FA-DE3A-E0FB-C1A5
void expectTransfersRefused(LinkRig& rig)
{
    rig.api.calls.clear();
    Frames buffer{};
    const auto written = rig.link.write(buffer);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), I2sError::NotOpen);
    const auto received = rig.link.read(buffer);
    ASSERT_FALSE(received.has_value());
    EXPECT_EQ(received.error(), I2sError::NotOpen);
    EXPECT_TRUE(rig.api.calls.empty());
}

}  // namespace

// uses-cert: stamp GOLD F82F-B676-3FC9-A4A4
TEST(I2sLinkTransfer, AfterAPowerCycleTransfersNeverReachTheDriver)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    powerCycle(rig);
    expectTransfersRefused(rig);
}

// uses-cert: stamp GOLD 841C-595F-51DF-6A3C
TEST(I2sLinkTransfer, WithTheDspOffTransfersNeverReachTheDriver)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.conditions.running = false;
    expectTransfersRefused(rig);
}

// uses-cert: stamp GOLD 7DDD-2E00-DB64-FDFD
TEST(I2sLinkTransfer, AStartAfterAPowerCycleLetsTransfersThroughAgain)
{
    LinkRig rig;
    rig.api.transferred = aio_test::kMovedFrames;
    ASSERT_TRUE(rig.link.start().has_value());
    powerCycle(rig);
    ASSERT_TRUE(rig.link.start().has_value());
    const Frames frames{};
    EXPECT_EQ(rig.link.write(frames), aio_test::kMovedFrames);
}

// uses-cert: stamp GOLD 79EF-FFA5-1E50-DE41
TEST(I2sLinkTransfer, WriteWhileNotOpenNeverReachesTheDriver)
{
    LinkRig rig;
    const Frames frames{};
    const auto written = rig.link.write(frames);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), I2sError::NotOpen);
    EXPECT_TRUE(rig.api.calls.empty());
}

// uses-cert: stamp GOLD 4F58-3DFC-1CFD-4853
TEST(I2sLinkTransfer, WriteUsesTheConstantTimeout)
{
    LinkRig rig;
    rig.api.transferred = aio_test::kMovedFrames;
    ASSERT_TRUE(rig.link.start().has_value());
    const Frames frames{};
    const auto written = rig.link.write(frames);
    EXPECT_EQ(written, aio_test::kMovedFrames);
    EXPECT_EQ(rig.api.lastTimeout, aio_test::kExpectedTimeout);
}

// uses-cert: stamp GOLD 4750-7879-DBF4-DC05
TEST(I2sLinkTransfer, AWriteTimeoutIsReportedAsSuch)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.api.failure = I2sError::Timeout;
    const Frames frames{};
    const auto written = rig.link.write(frames);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), I2sError::Timeout);
}

// uses-cert: stamp GOLD E2EA-3235-8E4E-64D2
TEST(I2sLinkTransfer, ReadWhileNotOpenNeverReachesTheDriver)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    ASSERT_TRUE(rig.link.stop().has_value());
    rig.api.calls.clear();
    Frames buffer{};
    const auto received = rig.link.read(buffer);
    ASSERT_FALSE(received.has_value());
    EXPECT_EQ(received.error(), I2sError::NotOpen);
    EXPECT_TRUE(rig.api.calls.empty());
}

// uses-cert: stamp GOLD 5C16-D079-E359-A3E7
TEST(I2sLinkTransfer, ReadUsesTheConstantTimeout)
{
    LinkRig rig;
    rig.api.transferred = aio_test::kMovedFrames;
    ASSERT_TRUE(rig.link.start().has_value());
    Frames buffer{};
    const auto received = rig.link.read(buffer);
    EXPECT_EQ(received, aio_test::kMovedFrames);
    EXPECT_EQ(rig.api.lastTimeout, aio_test::kExpectedTimeout);
}

// uses-cert: stamp GOLD C548-4A85-1A21-FD81
TEST(I2sLinkTransfer, AReadTimeoutIsReportedAsSuch)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.api.failure = I2sError::Timeout;
    Frames buffer{};
    const auto received = rig.link.read(buffer);
    ASSERT_FALSE(received.has_value());
    EXPECT_EQ(received.error(), I2sError::Timeout);
}

// uses-cert: stamp GOLD D1CC-39E3-A1E5-7DB0
TEST(I2sLinkTransfer, AChannelThatLostItsClockReadsStaleWithoutBeingClosed)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    powerCycle(rig);
    EXPECT_EQ(rig.link.state(), aio::I2sLinkState::Stale);
    EXPECT_EQ(rig.api.calls, std::vector<std::string>{"open"});
    ASSERT_TRUE(rig.link.start().has_value());
    EXPECT_EQ(rig.link.state(), aio::I2sLinkState::Open);
}
