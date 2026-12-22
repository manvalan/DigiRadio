// uses-cert: stamp-file GOLD 26CE-1C77-861E-77F8
/// @file
/// MdnsAnnouncer over a fake responder.
#include <gtest/gtest.h>

#include <string>

#include "boot/http_constants.hpp"
#include "fake_mdns_api.hpp"
#include "net_shell/mdns_announcer.hpp"
#include "net_shell_test_constants.hpp"

namespace {

using net_shell::MdnsError;
using net_shell_test::FakeMdnsApi;
using net_shell_test::kBoardMac;
using net_shell_test::kPaddedMac;

// uses-cert: stamp GOLD 2C4F-977A-8CBE-1E49
class MdnsAnnouncerTest : public ::testing::Test {
protected:
    FakeMdnsApi api_;
    net_shell::MdnsAnnouncer announcer_{api_, kBoardMac};
};

}  // namespace

// uses-cert: stamp GOLD 4EF1-6BF2-E4D7-945F
TEST(MdnsHostname, TakesTheLastThreeBytesAsTheLegacyFirmware)
{
    EXPECT_EQ(net_shell::mdnsHostname(kBoardMac), "igiradio-CC4DB4");
}

// uses-cert: stamp GOLD A7DF-9934-199C-8AC6
TEST(MdnsHostname, PadsEveryByteToTwoDigits)
{
    EXPECT_EQ(net_shell::mdnsHostname(kPaddedMac), "igiradio-0A0001");
}

// uses-cert: stamp GOLD FF7E-A283-FE5A-4A85
TEST_F(MdnsAnnouncerTest, AnnouncesTheHostnameAndTheHttpService)
{
    ASSERT_TRUE(announcer_.announce().has_value());

    EXPECT_EQ(api_.state.hostname, "igiradio-CC4DB4");
    EXPECT_EQ(announcer_.hostname(), api_.state.hostname);
    EXPECT_EQ(api_.state.service.instance, api_.state.hostname);
    EXPECT_EQ(api_.state.service.type, "_http");
    EXPECT_EQ(api_.state.service.proto, "_tcp");
    EXPECT_EQ(api_.state.service.port, boot::kHttpPort.value().value());
}

// uses-cert: stamp GOLD B1E5-9EF2-1651-8381
TEST_F(MdnsAnnouncerTest, AResponderThatDoesNotStartStopsTheAnnouncement)
{
    api_.faults.init = net_shell_test::kMdnsFault;

    const auto result = announcer_.announce();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), MdnsError::InitFailed);
    EXPECT_EQ(api_.state.hostnameSets, 0);
    EXPECT_EQ(api_.state.serviceAdds, 0);
}

// uses-cert: stamp GOLD D3FC-54C5-5A12-8F8E
TEST_F(MdnsAnnouncerTest, ARefusedHostnamePublishesNoService)
{
    api_.faults.hostname = net_shell_test::kMdnsFault;

    const auto result = announcer_.announce();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), MdnsError::HostnameFailed);
    EXPECT_EQ(api_.state.serviceAdds, 0);
}

// uses-cert: stamp GOLD 9E45-08DC-7F04-CEEA
TEST_F(MdnsAnnouncerTest, ARefusedServiceIsReported)
{
    api_.faults.service = net_shell_test::kMdnsFault;

    const auto result = announcer_.announce();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), MdnsError::ServiceFailed);
}

// uses-cert: stamp GOLD 8245-BB51-A894-919C
TEST_F(MdnsAnnouncerTest, ReannouncingSetsTheHostnameAgainOnly)
{
    ASSERT_TRUE(announcer_.announce().has_value());

    ASSERT_TRUE(announcer_.reannounce().has_value());

    EXPECT_EQ(api_.state.hostnameSets, 2);
    EXPECT_EQ(api_.state.serviceAdds, 1);
}

// uses-cert: stamp GOLD 8C75-8AC9-7763-13D0
TEST_F(MdnsAnnouncerTest, ReannouncingAfterAFailureDoesTheWholeAnnouncement)
{
    api_.faults.service = net_shell_test::kMdnsFault;
    ASSERT_FALSE(announcer_.announce().has_value());
    api_.faults.service = boot_shell::kEspOk;

    ASSERT_TRUE(announcer_.reannounce().has_value());

    EXPECT_EQ(api_.state.serviceAdds, 1);
    EXPECT_EQ(api_.state.service.type, "_http");
}
