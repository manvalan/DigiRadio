// uses-cert: stamp-file GOLD DD98-CF10-169E-56DE
/// @file
/// Host tests of the opening and closing of the ESP-IDF I2S link.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "audio_shell/esp_i2s_link.hpp"
#include "audio_shell_test_constants.hpp"
#include "fake_esp_i2s_channel_api.hpp"

namespace {

using aio_shell_test::FakeEspI2sChannelApi;
using aio_shell_test::kIdfFailCode;
using Calls = std::vector<std::string>;

/// Opens a link whose named step fails and returns what was called.
// uses-cert: stamp GOLD 7E80-7D29-6532-8608
Calls callsWhenFailing(const std::string& step)
{
    FakeEspI2sChannelApi api;
    api.failures[step] = kIdfFailCode;
    aio_shell::EspI2sLink link{api};
    const auto opened = link.open(aio::I2sLinkConfig::forBoard());
    EXPECT_EQ(
        opened, aio::I2sStatus{std::unexpected(aio::I2sError::OpenFailed)});
    return api.calls;
}

}  // namespace

// uses-cert: stamp GOLD A7F7-A46A-019E-7144
TEST(EspI2sLink, OpenCreatesSetsUpAndEnablesBothChannels)
{
    FakeEspI2sChannelApi api;
    aio_shell::EspI2sLink link{api};
    EXPECT_TRUE(link.open(aio::I2sLinkConfig::forBoard()).has_value());
    EXPECT_EQ(
        api.calls,
        (Calls{"new", "init tx", "init rx", "enable tx", "enable rx"}));
    EXPECT_EQ(api.config, aio::I2sLinkConfig::forBoard());
}

// uses-cert: stamp GOLD D613-A259-567A-99A2
TEST(EspI2sLink, AFailedCreationHasNothingToDelete)
{
    EXPECT_EQ(callsWhenFailing("new"), Calls{"new"});
}

// uses-cert: stamp GOLD 9FA8-FC29-77D7-8E15
TEST(EspI2sLink, AFailedSetUpDeletesBothChannels)
{
    EXPECT_EQ(
        callsWhenFailing("init tx"),
        (Calls{"new", "init tx", "delete tx", "delete rx"}));
    EXPECT_EQ(
        callsWhenFailing("init rx"),
        (Calls{"new", "init tx", "init rx", "delete tx", "delete rx"}));
}

// uses-cert: stamp GOLD D7F6-1F02-287A-8465
TEST(EspI2sLink, AFailedFirstEnableDisablesNothing)
{
    EXPECT_EQ(
        callsWhenFailing("enable tx"),
        (Calls{
            "new", "init tx", "init rx", "enable tx", "delete tx",
            "delete rx"}));
}

// uses-cert: stamp GOLD 60C1-E85D-4D65-97D1
TEST(EspI2sLink, AFailedSecondEnableStopsTheFirstChannel)
{
    EXPECT_EQ(
        callsWhenFailing("enable rx"),
        (Calls{
            "new", "init tx", "init rx", "enable tx", "enable rx",
            "disable tx", "delete tx", "delete rx"}));
}

// uses-cert: stamp GOLD 3BE9-C096-D7A5-80AE
TEST(EspI2sLink, ASecondOpenFailsWithoutASecondChannel)
{
    FakeEspI2sChannelApi api;
    aio_shell::EspI2sLink link{api};
    ASSERT_TRUE(link.open(aio::I2sLinkConfig::forBoard()).has_value());
    api.calls.clear();
    const auto again = link.open(aio::I2sLinkConfig::forBoard());
    ASSERT_FALSE(again.has_value());
    EXPECT_EQ(again.error(), aio::I2sError::OpenFailed);
    EXPECT_TRUE(api.calls.empty());
}

// uses-cert: stamp GOLD 1323-D673-8C9B-B145
TEST(EspI2sLink, CloseStopsAndDeletesBothChannels)
{
    FakeEspI2sChannelApi api;
    aio_shell::EspI2sLink link{api};
    ASSERT_TRUE(link.open(aio::I2sLinkConfig::forBoard()).has_value());
    api.calls.clear();
    link.close();
    EXPECT_EQ(
        api.calls,
        (Calls{"disable tx", "disable rx", "delete tx", "delete rx"}));
}

// uses-cert: stamp GOLD 74AC-1BAE-7356-66F7
TEST(EspI2sLink, CloseWithoutAChannelCallsNothing)
{
    FakeEspI2sChannelApi api;
    aio_shell::EspI2sLink link{api};
    link.close();
    EXPECT_TRUE(api.calls.empty());
}

// uses-cert: stamp GOLD 687A-3AC0-2B61-88BA
TEST(EspI2sLink, OpensAgainAfterClose)
{
    FakeEspI2sChannelApi api;
    aio_shell::EspI2sLink link{api};
    ASSERT_TRUE(link.open(aio::I2sLinkConfig::forBoard()).has_value());
    link.close();
    EXPECT_TRUE(link.open(aio::I2sLinkConfig::forBoard()).has_value());
}
