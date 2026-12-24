// uses-cert: stamp-file GOLD 1D57-78CE-777D-A98C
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
// uses-cert: stamp GOLD 4960-C3C4-FCF4-C742
bool offers(const std::string& recovery)
{
    const std::string body = manifestOffering(recovery);
    const auto manifest = api::parseReleaseManifest(body);
    EXPECT_TRUE(manifest.has_value());
    return manifest && manifest->recovery.has_value();
}

/// Whether the entry survives one member replaced.
// uses-cert: stamp GOLD 5164-2831-1C7C-703D
bool offersWith(const std::string& name, const std::string& value)
{
    Members members = goodRecovery();
    members[name] = value;
    return offers(bodyOf(members));
}

// uses-cert: stamp GOLD 0186-112F-08B3-2BD5
api::ExpectedRelease expectedRelease()
{
    return {api::BoardModel::DigiRadioV2,
            *api::ProjectName::make("digiradio_certified")};
}

}  // namespace

// uses-cert: stamp GOLD B861-965B-4E73-001B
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

// uses-cert: stamp GOLD 07FF-1D90-6771-1F2F
TEST(RecoveryMember, AManifestWithoutItIsReadAsBefore)
{
    const std::string body = bodyOf(api_test::goodMembers());

    const auto manifest = api::parseReleaseManifest(body);

    ASSERT_TRUE(manifest.has_value());
    EXPECT_FALSE(manifest->recovery.has_value());
    EXPECT_EQ(manifest->approved.size(), 1U);
}

// uses-cert: stamp GOLD B18F-7E40-8E01-3075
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

// uses-cert: stamp GOLD 0A2D-5679-40FB-A176
TEST(RecoveryMember, EveryMemberIsRequired)
{
    for (const auto& [name, value] : goodRecovery()) {
        Members members = goodRecovery();
        members.erase(name);
        EXPECT_FALSE(offers(bodyOf(members))) << name;
    }
}

// uses-cert: stamp GOLD E551-EB32-48B6-467A
TEST(SiteRecovery, GivesTheEntryOfTheManifestOfThisProject)
{
    api_test::FakeSiteFetch site;
    site.body = manifestOffering(bodyOf(goodRecovery()));
    const api::SiteRecovery offer{site, expectedRelease()};

    EXPECT_TRUE(offer.read().has_value());
    EXPECT_EQ(site.asked.url, api::SiteUrl::manifest().text());
}

// uses-cert: stamp GOLD CC25-7327-6882-73E8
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
