// uses-cert: stamp-file GOLD DEF6-6639-8929-975D
/// @file
/// Host tests of the reads and writes of the I2S link.

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "aio/i2s_link.hpp"
#include "audio_io_test_constants.hpp"
#include "i2s_link_rig.hpp"

namespace {

using aio::I2sError;
using aio_test::LinkRig;
using Samples = std::array<std::int32_t, aio_test::kBufferSamples>;

}  // namespace

// uses-cert: stamp GOLD FF1D-4D13-5669-79EA
TEST(I2sLinkTransfer, WriteWhileNotOpenNeverReachesTheDriver)
{
    LinkRig rig;
    const Samples samples{};
    const auto written = rig.link.write(samples);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), I2sError::NotOpen);
    EXPECT_TRUE(rig.api.calls.empty());
}

// uses-cert: stamp GOLD 252B-B2ED-CC4B-1DEB
TEST(I2sLinkTransfer, WriteUsesTheConstantTimeout)
{
    LinkRig rig;
    rig.api.transferred = aio_test::kMovedSamples;
    ASSERT_TRUE(rig.link.start().has_value());
    const Samples samples{};
    const auto written = rig.link.write(samples);
    EXPECT_EQ(written, aio_test::kMovedSamples);
    EXPECT_EQ(rig.api.lastTimeoutMs, aio_test::kExpectedTimeoutMs);
}

// uses-cert: stamp GOLD 90FA-9DB1-AA2B-2366
TEST(I2sLinkTransfer, AWriteTimeoutIsReportedAsSuch)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.api.failure = I2sError::Timeout;
    const Samples samples{};
    const auto written = rig.link.write(samples);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), I2sError::Timeout);
}

// uses-cert: stamp GOLD C21C-46F2-EF4C-B2BB
TEST(I2sLinkTransfer, ReadWhileNotOpenNeverReachesTheDriver)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    ASSERT_TRUE(rig.link.stop().has_value());
    rig.api.calls.clear();
    Samples buffer{};
    const auto received = rig.link.read(buffer);
    ASSERT_FALSE(received.has_value());
    EXPECT_EQ(received.error(), I2sError::NotOpen);
    EXPECT_TRUE(rig.api.calls.empty());
}

// uses-cert: stamp GOLD 61C3-77AA-16A2-108E
TEST(I2sLinkTransfer, ReadUsesTheConstantTimeout)
{
    LinkRig rig;
    rig.api.transferred = aio_test::kMovedSamples;
    ASSERT_TRUE(rig.link.start().has_value());
    Samples buffer{};
    const auto received = rig.link.read(buffer);
    EXPECT_EQ(received, aio_test::kMovedSamples);
    EXPECT_EQ(rig.api.lastTimeoutMs, aio_test::kExpectedTimeoutMs);
}

// uses-cert: stamp GOLD 2B5F-368A-A2EE-8C87
TEST(I2sLinkTransfer, AReadTimeoutIsReportedAsSuch)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.api.failure = I2sError::Timeout;
    Samples buffer{};
    const auto received = rig.link.read(buffer);
    ASSERT_FALSE(received.has_value());
    EXPECT_EQ(received.error(), I2sError::Timeout);
}
