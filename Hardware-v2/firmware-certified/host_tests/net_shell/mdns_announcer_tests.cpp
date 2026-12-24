// uses-cert: stamp-file GOLD 91BC-6937-30F7-8068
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

// uses-cert: stamp GOLD A6C9-5DAE-E022-3D51
class MdnsAnnouncerTest : public ::testing::Test {
protected:
    FakeMdnsApi api_;
    net_shell::MdnsAnnouncer announcer_{api_, kBoardMac};
};

}  // namespace

// uses-cert: stamp GOLD 62C9-46B9-CFF4-6CD6
TEST(MdnsHostname, TakesTheLastThreeBytesAsTheLegacyFirmware)
{
    EXPECT_EQ(net_shell::mdnsHostname(kBoardMac), "igiradio-CC4DB4");
}

// uses-cert: stamp GOLD 917E-7CEF-C4D3-31CC
TEST(MdnsHostname, PadsEveryByteToTwoDigits)
{
    EXPECT_EQ(net_shell::mdnsHostname(kPaddedMac), "igiradio-0A0001");
}

// uses-cert: stamp GOLD 696A-6A02-4B44-6FC7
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

// uses-cert: stamp GOLD 1BFB-13A5-51BA-5D08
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

// uses-cert: stamp GOLD A20F-6D9B-04F2-4A46
TEST_F(MdnsAnnouncerTest, ARefusedHostnamePublishesNoService)
{
    api_.faults.hostname = net_shell_test::kMdnsFault;

    const auto result = announcer_.announce();

    ASSERT_FALSE(result.has_value());
    EXPECT_FALSE(announcer_.published());
    EXPECT_EQ(result.error(), MdnsError::HostnameFailed);
    EXPECT_EQ(api_.state.serviceAdds, 0);
}

// uses-cert: stamp GOLD 0BBF-E158-0350-A5D0
TEST_F(MdnsAnnouncerTest, ARefusedServiceIsReported)
{
    api_.faults.service = net_shell_test::kMdnsFault;

    const auto result = announcer_.announce();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), MdnsError::ServiceFailed);
}

// uses-cert: stamp GOLD 575F-E1B9-35C4-2AC4
TEST_F(MdnsAnnouncerTest, ASecondAnnouncementCallsTheResponderNoMore)
{
    ASSERT_TRUE(announcer_.announce().has_value());
    api_.faults.init = net_shell_test::kMdnsFault;

    ASSERT_TRUE(announcer_.announce().has_value());

    EXPECT_EQ(api_.state.hostnameSets, 1);
    EXPECT_EQ(api_.state.serviceAdds, 1);
}

// uses-cert: stamp GOLD 6A85-896E-CE52-C033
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

// uses-cert: stamp GOLD 5B44-7793-C08A-A40D
TEST_F(MdnsAnnouncerTest, ARetryAfterARefusedHostnameStartsTheResponderOnce)
{
    api_.faults.hostname = net_shell_test::kMdnsFault;
    ASSERT_FALSE(announcer_.announce().has_value());
    api_.faults.hostname = boot_shell::kEspOk;

    ASSERT_TRUE(announcer_.announce().has_value());

    EXPECT_TRUE(announcer_.published());
    EXPECT_EQ(api_.state.inits, 1);
}

// uses-cert: stamp GOLD 5E86-0F82-68DF-7183
TEST_F(MdnsAnnouncerTest, ARetryAfterARefusedServiceStartsTheResponderOnce)
{
    api_.faults.service = net_shell_test::kMdnsFault;
    ASSERT_FALSE(announcer_.announce().has_value());
    api_.faults.service = boot_shell::kEspOk;

    ASSERT_TRUE(announcer_.announce().has_value());

    EXPECT_EQ(api_.state.inits, 1);
}

// uses-cert: stamp GOLD 5F7F-532A-3339-DCA9
TEST(FakeMdnsApi, RefusesASecondStartAsAStrictResponder)
{
    FakeMdnsApi api;
    ASSERT_TRUE(api.init().has_value());

    const auto second = api.init();

    ASSERT_FALSE(second.has_value());
    EXPECT_EQ(second.error(), net_shell_test::kMdnsAlreadyStarted);
}

// uses-cert: stamp GOLD 4E09-AA1F-C528-29EF
TEST_F(MdnsAnnouncerTest, NothingIsPublishedBeforeTheAnnouncement)
{
    EXPECT_FALSE(announcer_.published());
}

// uses-cert: stamp GOLD 2BB3-8CD7-758E-327B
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
