// uses-cert: stamp-file GOLD 374D-AF0A-CC0B-C054
/// @file
/// Host tests of the transfers of the ESP-IDF I2S link.

#include <array>

#include <gtest/gtest.h>

#include "audio_shell/esp_i2s_link.hpp"
#include "audio_shell_test_constants.hpp"
#include "fake_esp_i2s_channel_api.hpp"

namespace {

using aio_shell_test::FakeEspI2sChannelApi;
using aio_shell_test::kBufferSamples;
using aio_shell_test::kMovedSamples;
using aio_shell_test::kTimeoutMs;
using Samples = std::array<std::int32_t, kBufferSamples>;

/// A link already open on a fake seam.
// uses-cert: stamp GOLD 766D-1BE5-DE21-DB2E
class EspI2sLinkIo : public ::testing::Test {
protected:
    /// Opens the link before each test.
    // uses-cert: stamp GOLD 2816-DD87-9FC1-FAAB
    void SetUp() override
    {
        ASSERT_TRUE(link.open(aio::I2sLinkConfig::forBoard()).has_value());
        api.movedBytes = kMovedSamples * sizeof(std::int32_t);
    }

    /// Seam fake.
    FakeEspI2sChannelApi api;
    /// The link under test.
    aio_shell::EspI2sLink link{api};
    /// Samples that move.
    Samples samples{};
};

}  // namespace

// uses-cert: stamp GOLD 24FF-0572-6CC1-EA5C
TEST_F(EspI2sLinkIo, WritePassesTheTimeoutAndCountsSamples)
{
    EXPECT_EQ(link.write(samples, kTimeoutMs), kMovedSamples);
    EXPECT_EQ(api.lastTimeoutMs, kTimeoutMs);
    EXPECT_EQ(api.calls.back(), "write");
}

// uses-cert: stamp GOLD FD20-A485-8641-28FC
TEST_F(EspI2sLinkIo, ReadPassesTheTimeoutAndCountsSamples)
{
    EXPECT_EQ(link.read(samples, kTimeoutMs), kMovedSamples);
    EXPECT_EQ(api.lastTimeoutMs, kTimeoutMs);
    EXPECT_EQ(api.calls.back(), "read");
}

// uses-cert: stamp GOLD FFB4-4DAC-86E6-1A50
TEST_F(EspI2sLinkIo, AWriteThatWaitsTooLongIsATimeout)
{
    api.failures["write"] = aio_shell_test::kIdfTimeoutCode;
    const auto written = link.write(samples, kTimeoutMs);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), aio::I2sError::Timeout);
}

// uses-cert: stamp GOLD 26FA-1D5A-6044-D756
TEST_F(EspI2sLinkIo, AFailedReadIsAnIoFailure)
{
    api.failures["read"] = aio_shell_test::kIdfFailCode;
    const auto received = link.read(samples, kTimeoutMs);
    ASSERT_FALSE(received.has_value());
    EXPECT_EQ(received.error(), aio::I2sError::IoFailed);
}

// uses-cert: stamp GOLD 9839-BF58-9300-AAEF
TEST_F(EspI2sLinkIo, AClosedLinkMovesNothing)
{
    link.close();
    api.calls.clear();
    EXPECT_EQ(link.write(samples, kTimeoutMs).error(), aio::I2sError::NotOpen);
    EXPECT_EQ(link.read(samples, kTimeoutMs).error(), aio::I2sError::NotOpen);
    EXPECT_TRUE(api.calls.empty());
}
