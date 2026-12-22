// uses-cert: stamp-file GOLD 8C16-E3FA-BBDB-B9A7
/// @file
/// Tests of the servers of the time and of what the client is given.
#include <gtest/gtest.h>

#include <string_view>

#include "svc_shell/sntp_settings.hpp"

namespace {

// uses-cert: stamp GOLD CDF3-F115-0A93-0164
TEST(SntpSettings, PrefersTheDhcpServerAndHasTheTwoInrimServers)
{
    const auto settings = svc_shell::defaultSntpSettings();
    ASSERT_TRUE(settings.has_value());
    EXPECT_EQ(settings->dhcp, svc_shell::NtpDhcpMode::PreferDhcp);
    EXPECT_EQ(settings->fixed.front().text(), "ntp1.inrim.it");
    EXPECT_EQ(settings->fixed.back().text(), "ntp2.inrim.it");
}

// uses-cert: stamp GOLD A3F2-5C99-1894-B5CA
TEST(SntpPlan, LeavesTheFirstPlaceToTheDhcpServer)
{
    const auto settings = svc_shell::defaultSntpSettings();
    ASSERT_TRUE(settings.has_value());
    const auto plan = svc_shell::sntpPlanOf(*settings);
    EXPECT_TRUE(plan.serverFromDhcp);
    EXPECT_TRUE(plan.renewAfterNewAddress);
    EXPECT_EQ(plan.firstFixedIndex, 1U);
    EXPECT_EQ(std::string_view(plan.fixed.front()), "ntp1.inrim.it");
    EXPECT_EQ(std::string_view(plan.fixed.back()), "ntp2.inrim.it");
}

}  // namespace
