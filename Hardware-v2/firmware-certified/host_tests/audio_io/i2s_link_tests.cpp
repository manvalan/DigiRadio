// uses-cert: stamp-file GOLD B719-4366-A8A3-4725
/// @file
/// Host tests of the I2S link state machine.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "aio/i2s_link.hpp"
#include "i2s_link_rig.hpp"

namespace {

using aio::I2sError;
using aio::I2sLinkState;
using aio_test::LinkRig;
using Calls = std::vector<std::string>;

}  // namespace

// uses-cert: stamp GOLD 713D-DC32-5638-2D4F
TEST(I2sLink, StartsParkedAndTouchesNothing)
{
    const LinkRig rig;
    EXPECT_EQ(rig.link.state(), I2sLinkState::Parked);
    EXPECT_TRUE(rig.api.calls.empty());
}

// uses-cert: stamp GOLD 88B6-DF02-E15B-71B0
TEST(I2sLink, StartOpensTheChannelWithTheConfiguration)
{
    LinkRig rig;
    EXPECT_TRUE(rig.link.start().has_value());
    EXPECT_EQ(rig.link.state(), I2sLinkState::Open);
    EXPECT_EQ(rig.api.calls, Calls{"open"});
    EXPECT_EQ(rig.api.opened, aio::I2sLinkConfig::forBoard());
}
