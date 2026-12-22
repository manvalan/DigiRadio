// uses-cert: stamp-file GOLD C658-B0F5-43D9-B50E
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

// uses-cert: stamp GOLD 0FC7-13F1-DAD6-C8F2
TEST_F(MdnsAnnouncerTest, AResponderThatDoesNotStartStopsTheAnnouncement)
{
    api_.faults.init = net_shell_test::kMdnsFault;

    const auto result = announcer_.announce();

    ASSERT_FALSE(result.has_value());
    EXPECT_FALSE(announcer_.published());
    EXPECT_EQ(result.error(), MdnsError::InitFailed);
    EXPECT_EQ(api_.state.hostnameSets, 0);
    EXPECT_EQ(api_.state.serviceAdds, 0);
}

// uses-cert: stamp GOLD BC53-2323-26AF-6C96
TEST_F(MdnsAnnouncerTest, ARefusedHostnamePublishesNoService)
{
    api_.faults.hostname = net_shell_test::kMdnsFault;

    const auto result = announcer_.announce();

    ASSERT_FALSE(result.has_value());
    EXPECT_FALSE(announcer_.published());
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

// uses-cert: stamp GOLD 55C4-8722-17AC-28AF
TEST_F(MdnsAnnouncerTest, ASecondAnnouncementCallsTheResponderNoMore)
{
    ASSERT_TRUE(announcer_.announce().has_value());
    api_.faults.init = net_shell_test::kMdnsFault;

    ASSERT_TRUE(announcer_.announce().has_value());

    EXPECT_EQ(api_.state.hostnameSets, 1);
    EXPECT_EQ(api_.state.serviceAdds, 1);
}

// uses-cert: stamp GOLD 7C7E-CB15-1C55-8127
TEST_F(MdnsAnnouncerTest, ARetryAfterAFailurePublishesTheService)
{
    api_.faults.service = net_shell_test::kMdnsFault;
    ASSERT_FALSE(announcer_.announce().has_value());
    EXPECT_FALSE(announcer_.published());
    api_.faults.service = boot_shell::kEspOk;

    ASSERT_TRUE(announcer_.announce().has_value());

    EXPECT_TRUE(announcer_.published());
    EXPECT_EQ(api_.state.serviceAdds, 1);
    EXPECT_EQ(api_.state.service.type, "_http");
}

// uses-cert: stamp GOLD 7AC7-BECB-107B-F88B
TEST_F(MdnsAnnouncerTest, ARetryAfterARefusedHostnameStartsTheResponderOnce)
{
    api_.faults.hostname = net_shell_test::kMdnsFault;
    ASSERT_FALSE(announcer_.announce().has_value());
    api_.faults.hostname = boot_shell::kEspOk;

    ASSERT_TRUE(announcer_.announce().has_value());

    EXPECT_TRUE(announcer_.published());
    EXPECT_EQ(api_.state.inits, 1);
}

// uses-cert: stamp GOLD 2AAF-3177-9098-8A35
TEST_F(MdnsAnnouncerTest, ARetryAfterARefusedServiceStartsTheResponderOnce)
{
    api_.faults.service = net_shell_test::kMdnsFault;
    ASSERT_FALSE(announcer_.announce().has_value());
    api_.faults.service = boot_shell::kEspOk;

    ASSERT_TRUE(announcer_.announce().has_value());

    EXPECT_EQ(api_.state.inits, 1);
}

// uses-cert: stamp GOLD 16BD-D3B1-A946-5F67
TEST(FakeMdnsApi, RefusesASecondStartAsAStrictResponder)
{
    FakeMdnsApi api;
    ASSERT_TRUE(api.init().has_value());

    const auto second = api.init();

    ASSERT_FALSE(second.has_value());
    EXPECT_EQ(second.error(), net_shell_test::kMdnsAlreadyStarted);
}

// uses-cert: stamp GOLD 2F35-C9D1-4F9E-2992
TEST_F(MdnsAnnouncerTest, NothingIsPublishedBeforeTheAnnouncement)
{
    EXPECT_FALSE(announcer_.published());
}

// uses-cert: stamp GOLD 7C25-55D1-82B3-15BA
TEST(FakeMdnsApi, RefusesTheSameServiceTwiceAsTheComponent)
{
    FakeMdnsApi api;
    const net_shell::MdnsService service{"igiradio", "_http", "_tcp",
                                         boot::kHttpPort.value().value()};
    ASSERT_TRUE(api.addService(service).has_value());

    const auto second = api.addService(service);

    ASSERT_FALSE(second.has_value());
    EXPECT_EQ(second.error(), net_shell_test::kMdnsServiceExists);
}
