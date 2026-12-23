// uses-cert: stamp-file GOLD DCFF-257F-9DCA-B6B8
/// @file
/// The fetch of the release site over a fake HTTPS client.
#include <gtest/gtest.h>

#include <array>
#include <string>
#include <string_view>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/idf_site_fetch.hpp"
#include "fake_esp_site_api.hpp"
#include "site_test_constants.hpp"

namespace {

using api::SiteFetchError;
using boot_shell_test::FakeEspSiteApi;
using boot_shell_test::FakeTimeline;

// uses-cert: stamp GOLD 2DB5-BF57-FD22-F6BB
struct Rig {
    FakeTimeline time;
    FakeEspSiteApi client{time};
    boot_shell::IdfSiteFetch site{{client, time, {}}};
    std::array<std::byte, boot_shell_test::kBufferBytes> buffer{};

    // uses-cert: stamp GOLD 7A33-C2D5-6C1F-73F0
    auto fetch() { return site.fetch(api::SiteUrl::manifest(), buffer); }

    // uses-cert: stamp GOLD B99A-B49F-7A2D-FBED
    void expectFailure(SiteFetchError error)
    {
        const auto body = fetch();

        ASSERT_FALSE(body.has_value());
        EXPECT_EQ(body.error(), error);
        EXPECT_EQ(client.traffic.closed, 1);
    }
};

// uses-cert: stamp GOLD FD4A-6F96-7D7C-F43E
std::string_view textOf(std::span<const std::byte> body)
{
    return {reinterpret_cast<const char*>(body.data()), body.size()};
}

}  // namespace

// uses-cert: stamp GOLD 7DC2-D509-8C7B-8051
TEST(IdfSiteFetch, GivesTheBodyOfTheUrlInTheBuffer)
{
    Rig rig;
    rig.client.body = std::string(boot_shell_test::kLongBodyBytes, 'x');

    const auto body = rig.fetch();

    ASSERT_TRUE(body.has_value());
    EXPECT_EQ(textOf(*body), rig.client.body);
    EXPECT_EQ(body->data(), rig.buffer.data());
    EXPECT_EQ(rig.client.traffic.url, api::kManifestUrl);
    EXPECT_EQ(rig.client.traffic.closed, 1);
}

// uses-cert: stamp GOLD EE70-B2EC-2F06-A885
TEST(IdfSiteFetch, ATestBuildReadsItsOwnAddress)
{
    Rig rig;
    boot_shell::IdfSiteFetch site{
        {rig.client, rig.time, boot_shell_test::kTestUrl}};

    ASSERT_TRUE(site.fetch(api::SiteUrl::manifest(), rig.buffer));

    EXPECT_EQ(rig.client.traffic.url, boot_shell_test::kTestUrl);
}

// uses-cert: stamp GOLD 9093-EADF-637A-43A2
TEST(IdfSiteFetch, OnlyStatus200IsABodyAndNoRedirectIsFollowed)
{
    for (const auto& row : boot_shell_test::kRefusedStatuses) {
        Rig rig;
        rig.client.status = row.status;

        rig.expectFailure(row.error);
    }
}

// uses-cert: stamp GOLD 7236-4896-0C23-218F
TEST(IdfSiteFetch, ABodyThatFillsTheBufferIsTooLarge)
{
    Rig fits;
    fits.client.body = std::string(boot_shell_test::kBufferBytes - 1, 'x');
    Rig full;
    full.client.body = std::string(boot_shell_test::kBufferBytes, 'x');

    EXPECT_TRUE(fits.fetch().has_value());
    full.expectFailure(SiteFetchError::TooLarge);
}

// uses-cert: stamp GOLD 7CF8-BD7A-F8E9-CE42
TEST(IdfSiteFetch, NoConnectionAndABrokenBodyAreUnreachable)
{
    Rig refused;
    refused.client.status = std::unexpected(boot_shell::kEspFail);
    Rig dropped;
    dropped.client.readFailure = boot_shell::kEspFail;
    Rig cut;
    cut.client.whole = false;

    refused.expectFailure(SiteFetchError::Unreachable);
    dropped.expectFailure(SiteFetchError::Unreachable);
    cut.expectFailure(SiteFetchError::Unreachable);
}

// uses-cert: stamp GOLD D5B6-B912-1B03-B506
TEST(IdfSiteFetch, AClientTimeoutOrAPassedDeadlineIsTimeout)
{
    Rig silent;
    silent.client.readFailure = boot_shell::kEspErrHttpEagain;
    Rig slowConnect;
    slowConnect.client.step = boot_shell_test::kPastDeadline;
    slowConnect.client.status = std::unexpected(boot_shell::kEspFail);
    Rig slowBody;
    slowBody.client.step = boot_shell_test::kHalfDeadline;
    slowBody.client.body =
        std::string(boot_shell_test::kLongBodyBytes, 'x');

    silent.expectFailure(SiteFetchError::Timeout);
    slowConnect.expectFailure(SiteFetchError::Timeout);
    slowBody.expectFailure(SiteFetchError::Timeout);
}
