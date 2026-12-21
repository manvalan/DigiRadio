// uses-cert: stamp-file GOLD 249A-FE43-DF41-EC12
/// @file
/// Host tests of the reads and writes of the I2S link.

#include <array>

#include <gtest/gtest.h>

#include "aio/i2s_link.hpp"
#include "audio_io_test_constants.hpp"
#include "i2s_link_rig.hpp"

namespace {

using aio::I2sError;
using aio_test::LinkRig;
using Frames = std::array<aio::PcmFrame, aio_test::kBufferFrames>;

}  // namespace

// uses-cert: stamp GOLD 984F-1661-CE4F-93FC
TEST(I2sLinkTransfer, WriteWhileNotOpenNeverReachesTheDriver)
{
    LinkRig rig;
    const Frames frames{};
    const auto written = rig.link.write(frames);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), I2sError::NotOpen);
    EXPECT_TRUE(rig.api.calls.empty());
}

// uses-cert: stamp GOLD FD37-A289-F453-E3B6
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

// uses-cert: stamp GOLD 4EBE-4D5E-FF7D-3FDF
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

// uses-cert: stamp GOLD C28B-6B90-4173-61C8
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

// uses-cert: stamp GOLD 5705-2F9E-F0BC-729F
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

// uses-cert: stamp GOLD B2AD-4F64-A4D2-4BD6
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
