// uses-cert: stamp-file GOLD 4A95-D841-465E-784F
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
// uses-cert: stamp GOLD CBA1-D615-49D1-64E3
class EspI2sLinkIo : public ::testing::Test {
protected:
    /// Opens the link before each test.
    // uses-cert: stamp GOLD 7806-852C-6F43-6BB6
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

// uses-cert: stamp GOLD 0B79-F463-13A9-DD9C
TEST_F(EspI2sLinkIo, WritePassesTheTimeoutAndCountsSamples)
{
    EXPECT_EQ(link.write(frames, kTimeout), kMoved);
    EXPECT_EQ(api.lastTimeout, kTimeout);
    EXPECT_EQ(api.calls.back(), "write");
}

// uses-cert: stamp GOLD F810-72D4-0479-26F5
TEST_F(EspI2sLinkIo, ReadPassesTheTimeoutAndCountsSamples)
{
    EXPECT_EQ(link.read(frames, kTimeout), kMoved);
    EXPECT_EQ(api.lastTimeout, kTimeout);
    EXPECT_EQ(api.calls.back(), "read");
}

// uses-cert: stamp GOLD 4A7B-58CB-CF98-9F82
TEST_F(EspI2sLinkIo, AWriteThatWaitsTooLongIsATimeout)
{
    api.failures["write"] = aio_shell_test::kIdfTimeoutCode;
    const auto written = link.write(frames, kTimeout);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), aio::I2sError::Timeout);
}

// uses-cert: stamp GOLD 4A11-E4D5-E2CB-94A7
TEST_F(EspI2sLinkIo, AFailedReadIsAnIoFailure)
{
    api.failures["read"] = aio_shell_test::kIdfFailCode;
    const auto received = link.read(frames, kTimeout);
    ASSERT_FALSE(received.has_value());
    EXPECT_EQ(received.error(), aio::I2sError::IoFailed);
}

// uses-cert: stamp GOLD B0EB-8372-4F01-AB76
TEST_F(EspI2sLinkIo, AClosedLinkMovesNothing)
{
    link.close();
    api.calls.clear();
    EXPECT_EQ(link.write(frames, kTimeout).error(), aio::I2sError::NotOpen);
    EXPECT_EQ(link.read(frames, kTimeout).error(), aio::I2sError::NotOpen);
    EXPECT_TRUE(api.calls.empty());
}
