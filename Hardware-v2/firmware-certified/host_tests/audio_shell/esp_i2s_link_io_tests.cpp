// uses-cert: stamp-file GOLD 79A5-18FF-C9FE-3909
/// @file
/// Host tests of the transfers of the ESP-IDF I2S link.

#include <array>

#include <gtest/gtest.h>

#include "audio_shell/esp_i2s_link.hpp"
#include "audio_shell_test_constants.hpp"
#include "fake_esp_i2s_channel_api.hpp"

namespace {

using aio_shell_test::FakeEspI2sChannelApi;
using aio_shell_test::kBufferFrames;
using aio_shell_test::kMovedFrames;
using aio_shell_test::kTimeout;
using Frames = std::array<aio::PcmFrame, kBufferFrames>;
constexpr aio::FrameCount kMoved{kMovedFrames};

/// A link already open on a fake seam.
// uses-cert: stamp GOLD 6181-43A7-715B-3BB1
class EspI2sLinkIo : public ::testing::Test {
protected:
    /// Opens the link before each test.
    // uses-cert: stamp GOLD 71D1-7F77-BA8A-747A
    void SetUp() override
    {
        ASSERT_TRUE(link.open(aio::I2sLinkConfig::forBoard()).has_value());
        api.movedBytes = core::Size<core::bytes>{
            kMovedFrames * sizeof(aio::PcmFrame)};
    }

    /// Seam fake.
    FakeEspI2sChannelApi api;
    /// The link under test.
    aio_shell::EspI2sLink link{api};
    /// Frames that move.
    Frames frames{};
};

}  // namespace

// uses-cert: stamp GOLD D4FD-B02F-A532-E5F7
TEST_F(EspI2sLinkIo, WritePassesTheTimeoutAndCountsSamples)
{
    EXPECT_EQ(link.write(frames, kTimeout), kMoved);
    EXPECT_EQ(api.lastTimeout, kTimeout);
    EXPECT_EQ(api.calls.back(), "write");
}

// uses-cert: stamp GOLD DDED-F539-47D1-69ED
TEST_F(EspI2sLinkIo, ReadPassesTheTimeoutAndCountsSamples)
{
    EXPECT_EQ(link.read(frames, kTimeout), kMoved);
    EXPECT_EQ(api.lastTimeout, kTimeout);
    EXPECT_EQ(api.calls.back(), "read");
}

// uses-cert: stamp GOLD 0174-2E43-D7D9-E025
TEST_F(EspI2sLinkIo, AWriteThatWaitsTooLongIsATimeout)
{
    api.failures["write"] = aio_shell_test::kIdfTimeoutCode;
    const auto written = link.write(frames, kTimeout);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), aio::I2sError::Timeout);
}

// uses-cert: stamp GOLD 5C7A-6671-1DAB-7356
TEST_F(EspI2sLinkIo, AFailedReadIsAnIoFailure)
{
    api.failures["read"] = aio_shell_test::kIdfFailCode;
    const auto received = link.read(frames, kTimeout);
    ASSERT_FALSE(received.has_value());
    EXPECT_EQ(received.error(), aio::I2sError::IoFailed);
}

// uses-cert: stamp GOLD 1094-B27F-3E7D-EDB2
TEST_F(EspI2sLinkIo, AClosedLinkMovesNothing)
{
    link.close();
    api.calls.clear();
    EXPECT_EQ(link.write(frames, kTimeout).error(), aio::I2sError::NotOpen);
    EXPECT_EQ(link.read(frames, kTimeout).error(), aio::I2sError::NotOpen);
    EXPECT_TRUE(api.calls.empty());
}
