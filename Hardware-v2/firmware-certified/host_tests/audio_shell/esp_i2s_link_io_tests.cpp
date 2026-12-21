// uses-cert: stamp-file GOLD 6F97-BC76-AA89-5C70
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
using aio_shell_test::kTimeout;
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

// uses-cert: stamp GOLD 458D-2E29-439A-5651
TEST_F(EspI2sLinkIo, WritePassesTheTimeoutAndCountsSamples)
{
    EXPECT_EQ(link.write(samples, kTimeout), kMovedSamples);
    EXPECT_EQ(api.lastTimeout, kTimeout);
    EXPECT_EQ(api.calls.back(), "write");
}

// uses-cert: stamp GOLD 95EC-2EEF-62B4-2588
TEST_F(EspI2sLinkIo, ReadPassesTheTimeoutAndCountsSamples)
{
    EXPECT_EQ(link.read(samples, kTimeout), kMovedSamples);
    EXPECT_EQ(api.lastTimeout, kTimeout);
    EXPECT_EQ(api.calls.back(), "read");
}

// uses-cert: stamp GOLD EF79-9A7C-AF80-48DF
TEST_F(EspI2sLinkIo, AWriteThatWaitsTooLongIsATimeout)
{
    api.failures["write"] = aio_shell_test::kIdfTimeoutCode;
    const auto written = link.write(samples, kTimeout);
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), aio::I2sError::Timeout);
}

// uses-cert: stamp GOLD 7847-645A-4A49-D788
TEST_F(EspI2sLinkIo, AFailedReadIsAnIoFailure)
{
    api.failures["read"] = aio_shell_test::kIdfFailCode;
    const auto received = link.read(samples, kTimeout);
    ASSERT_FALSE(received.has_value());
    EXPECT_EQ(received.error(), aio::I2sError::IoFailed);
}

// uses-cert: stamp GOLD 387A-EE5B-7340-B7EA
TEST_F(EspI2sLinkIo, AClosedLinkMovesNothing)
{
    link.close();
    api.calls.clear();
    EXPECT_EQ(link.write(samples, kTimeout).error(), aio::I2sError::NotOpen);
    EXPECT_EQ(link.read(samples, kTimeout).error(), aio::I2sError::NotOpen);
    EXPECT_TRUE(api.calls.empty());
}
