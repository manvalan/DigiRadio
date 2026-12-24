// uses-cert: stamp-file GOLD DA0C-7864-FB8E-5661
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
// uses-cert: stamp GOLD 39ED-41EB-E92D-16D1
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

// uses-cert: stamp GOLD C4A7-2ECB-74FD-87CF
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

// uses-cert: stamp GOLD D1BA-2658-3F94-6EEC
TEST(EspI2sLink, AFailedCreationHasNothingToDelete)
{
    EXPECT_EQ(callsWhenFailing("new"), Calls{"new"});
}

// uses-cert: stamp GOLD 492E-1E71-1F4B-C1C2
TEST(EspI2sLink, AFailedSetUpDeletesBothChannels)
{
    EXPECT_EQ(
        callsWhenFailing("init tx"),
        (Calls{"new", "init tx", "delete tx", "delete rx"}));
    EXPECT_EQ(
        callsWhenFailing("init rx"),
        (Calls{"new", "init tx", "init rx", "delete tx", "delete rx"}));
}

// uses-cert: stamp GOLD 5197-5FBD-C6DE-6730
TEST(EspI2sLink, AFailedFirstEnableDisablesNothing)
{
    EXPECT_EQ(
        callsWhenFailing("enable tx"),
        (Calls{
            "new", "init tx", "init rx", "enable tx", "delete tx",
            "delete rx"}));
}

// uses-cert: stamp GOLD 9A61-90B9-0C2E-DB56
TEST(EspI2sLink, AFailedSecondEnableStopsTheFirstChannel)
{
    EXPECT_EQ(
        callsWhenFailing("enable rx"),
        (Calls{
            "new", "init tx", "init rx", "enable tx", "enable rx",
            "disable tx", "delete tx", "delete rx"}));
}

// uses-cert: stamp GOLD 4A66-BC0A-6307-3E39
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

// uses-cert: stamp GOLD CD7E-5B99-7D87-9BA0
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

// uses-cert: stamp GOLD 54DE-F58B-7472-E316
TEST(EspI2sLink, CloseWithoutAChannelCallsNothing)
{
    FakeEspI2sChannelApi api;
    aio_shell::EspI2sLink link{api};
    link.close();
    EXPECT_TRUE(api.calls.empty());
}

// uses-cert: stamp GOLD 7FEA-B3CC-9C5A-6BBA
TEST(EspI2sLink, OpensAgainAfterClose)
{
    FakeEspI2sChannelApi api;
    aio_shell::EspI2sLink link{api};
    ASSERT_TRUE(link.open(aio::I2sLinkConfig::forBoard()).has_value());
    link.close();
    EXPECT_TRUE(link.open(aio::I2sLinkConfig::forBoard()).has_value());
}
