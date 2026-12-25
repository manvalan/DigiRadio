// uses-cert: stamp-file GOLD 35F0-168B-ED14-25A4
/// @file
/// The "recovery" member of the manifest: read when good, ignored when not,
/// and never the reason to refuse a manifest.

#include <gtest/gtest.h>

#include <string>
#include <utility>

#include "api/release_manifest.hpp"
#include "api/site_recovery.hpp"
#include "fake_site_fetch.hpp"
#include "recovery_manifest_text.hpp"
#include "release_test_constants.hpp"

namespace {

using api_test::bodyOf;
using api_test::goodRecovery;
using api_test::manifestOffering;
using api_test::Members;

/// Whether a good manifest with this "recovery" gives an entry; the
/// manifest itself must be read.
// uses-cert: stamp GOLD 33A5-AF07-F4B4-E94C
bool offers(const std::string& recovery)
{
    const std::string body = manifestOffering(recovery);
    const auto manifest = api::parseReleaseManifest(body);
    EXPECT_TRUE(manifest.has_value());
    return manifest && manifest->recovery.has_value();
}

/// Whether the entry survives one member replaced.
// uses-cert: stamp GOLD 2CA6-3ADF-7CC6-C7D1
bool offersWith(const std::string& name, const std::string& value)
{
    Members members = goodRecovery();
    members[name] = value;
    return offers(bodyOf(members));
}

// uses-cert: stamp GOLD 48FA-698B-A6CE-9946
api::ExpectedRelease expectedRelease()
{
    return {api::BoardModel::DigiRadioV2,
            *api::ProjectName::make("digiradio_certified")};
}

}  // namespace

// uses-cert: stamp GOLD 002A-A978-86FD-F333
TEST(RecoveryMember, AGoodMemberGivesItsEntry)
{
    const std::string body = manifestOffering(bodyOf(goodRecovery()));

    const auto manifest = api::parseReleaseManifest(body);

    ASSERT_TRUE(manifest && manifest->recovery);
    EXPECT_EQ(manifest->recovery->version().text(), "v1.2.3");
    EXPECT_EQ(manifest->recovery->url().text(), api_test::kImageUrl);
    EXPECT_EQ(manifest->recovery->size().value().value(),
              api_test::kImageSize);
}

// uses-cert: stamp GOLD 6E91-8AE8-A816-F89F
TEST(RecoveryMember, AManifestWithoutItIsReadAsBefore)
{
    const std::string body = bodyOf(api_test::goodMembers());

    const auto manifest = api::parseReleaseManifest(body);

    ASSERT_TRUE(manifest.has_value());
    EXPECT_FALSE(manifest->recovery.has_value());
    EXPECT_EQ(manifest->approved.size(), 1U);
}

// uses-cert: stamp GOLD 432B-0E23-7891-08D2
TEST(RecoveryMember, ABadMemberIsIgnoredNotRefused)
{
    EXPECT_FALSE(offers("1"));
    EXPECT_FALSE(offers("null"));
    EXPECT_FALSE(offersWith("version", api_test::jsonText("1.2.3")));
    EXPECT_FALSE(offersWith("url", api_test::jsonText("http://x/a.bin")));
    EXPECT_FALSE(offersWith("size", "0"));
    EXPECT_FALSE(offersWith("size", api_test::jsonText("1")));
    EXPECT_FALSE(offersWith("sha256", api_test::jsonText("00")));
    EXPECT_FALSE(offersWith("approved", "[]"));
    EXPECT_FALSE(offersWith("approved", "[1]"));
    EXPECT_FALSE(offersWith("approved", "1"));
}

// uses-cert: stamp GOLD 1624-2E33-7D26-1966
TEST(RecoveryMember, EveryMemberIsRequired)
{
    for (const auto& [name, value] : goodRecovery()) {
        Members members = goodRecovery();
        members.erase(name);
        EXPECT_FALSE(offers(bodyOf(members))) << name;
    }
}

// uses-cert: stamp GOLD B660-8D1E-4AD3-501F
TEST(SiteRecovery, GivesTheEntryOfTheManifestOfThisProject)
{
    api_test::FakeSiteFetch site;
    site.body = manifestOffering(bodyOf(goodRecovery()));
    const api::SiteRecovery offer{site, expectedRelease()};

    EXPECT_TRUE(offer.read().has_value());
    EXPECT_EQ(site.asked.url, api::SiteUrl::manifest().text());
}

// uses-cert: stamp GOLD 635B-7C82-1CF7-6502
TEST(SiteRecovery, GivesNothingOfAnotherProjectOrOfNoSite)
{
    api_test::FakeSiteFetch site;
    Members members = api_test::goodMembers();
    members["project"] = api_test::jsonText("another");
    members["recovery"] = bodyOf(goodRecovery());
    site.body = bodyOf(members);
    const api::SiteRecovery offer{site, expectedRelease()};

    EXPECT_FALSE(offer.read().has_value());
    site.failure = api::SiteFetchError::Unreachable;
    EXPECT_FALSE(offer.read().has_value());
}
