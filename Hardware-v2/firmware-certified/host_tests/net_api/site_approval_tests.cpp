// uses-cert: stamp-file GOLD 3954-A868-1F84-EB70
/// @file
/// The approval of an image over a fake release site: every manifest of the
/// test plan of U7 and every failure of the read.
#include <gtest/gtest.h>

#include <string>

#include "api/site_approval.hpp"
#include "fake_site_fetch.hpp"
#include "manifest_text.hpp"
#include "release_test_constants.hpp"

namespace {

using api::SiteApprovalOutcome;
using api::SiteFetchError;
using boot::ApprovalVerdict;
using api_test::bodyOf;
using api_test::goodMembers;
using api_test::jsonText;
using api_test::Members;

/// A manifest that approves the digest of the tests.
// uses-cert: stamp GOLD A9A0-8E6E-DFC5-E5F0
Members approvingMembers()
{
    Members members = goodMembers();
    members["sha256"] = jsonText(api_test::kOtherDigestHex);
    members["approved"] = "[" + jsonText(api_test::kDigestHex) + "]";
    return members;
}

/// A good manifest padded to the given number of bytes.
// uses-cert: stamp GOLD A6D7-8C99-8C35-D891
std::string paddedBody(std::size_t bytes)
{
    std::string body = bodyOf(approvingMembers());
    return body + std::string(bytes - body.size(), ' ');
}

// uses-cert: stamp GOLD 7ED5-BA05-A529-CA0D
struct Rig {
    api_test::FakeSiteFetch site;
    api::SiteApproval approval{
        site, {api::BoardModel::DigiRadioV2,
               *api::ProjectName::make(api::kReleaseProjectName)}};

        // uses-cert: stamp GOLD 1A42-4FFC-E027-E134
        ApprovalVerdict ask()
    {
        const auto image =
            *api::ImageDigest::fromHex(api_test::kDigestHex);
        return approval.approvalOf(image.digest());
    }
};

/// Asks over a body and expects the outcome, and the verdict it means.
// uses-cert: stamp GOLD 3782-6AD1-49BA-46A9
void expectOutcome(const std::string& body, SiteApprovalOutcome outcome)
{
    Rig rig;
    rig.site.body = body;

    const ApprovalVerdict verdict = rig.ask();

    EXPECT_EQ(rig.approval.outcome(), outcome) << body;
    EXPECT_EQ(verdict, outcome == SiteApprovalOutcome::Approved
                           ? ApprovalVerdict::Approved
                           : ApprovalVerdict::Withheld)
        << body;
}

/// The good manifest with one member replaced.
// uses-cert: stamp GOLD BA91-9D8D-A0D9-4ED0
void expectOutcomeWith(const std::string& name, const std::string& value,
                       SiteApprovalOutcome outcome)
{
    Members members = approvingMembers();
    members[name] = value;
    expectOutcome(bodyOf(members), outcome);
}

// uses-cert: stamp GOLD FFA5-4148-416F-7FA7
struct BadRead {
    SiteFetchError error;
    SiteApprovalOutcome outcome;
};

}  // namespace

// uses-cert: stamp GOLD 06BC-F98F-2519-28F5
TEST(SiteApproval, NothingIsCheckedBeforeTheFirstQuestion)
{
    Rig rig;

    EXPECT_EQ(rig.approval.outcome(), SiteApprovalOutcome::NotChecked);
}

// uses-cert: stamp GOLD BB84-4D5D-C535-1310
TEST(SiteApproval, ReadsTheFixedManifestWithRoomForOneByteTooMany)
{
    Rig rig;
    rig.site.body = bodyOf(approvingMembers());

    EXPECT_EQ(rig.ask(), ApprovalVerdict::Approved);
    EXPECT_EQ(rig.site.asked.url, api::kManifestUrl);
    EXPECT_EQ(rig.site.asked.capacity, api_test::kManifestBufferBytes);
}

// uses-cert: stamp GOLD 725C-391F-E23C-D38B
TEST(SiteApproval, ApprovesOnlyAListedDigest)
{
    expectOutcome(bodyOf(approvingMembers()), SiteApprovalOutcome::Approved);
    expectOutcomeWith("approved",
                      "[" + jsonText(api_test::kOtherDigestHex) + "]",
                      SiteApprovalOutcome::NotListed);
    expectOutcomeWith("approved", "[]", SiteApprovalOutcome::NotListed);
}

// uses-cert: stamp GOLD 942B-9A6D-1314-259E
TEST(SiteApproval, TheFileDigestIsNoApproval)
{
    Members members = approvingMembers();
    members["sha256"] = jsonText(api_test::kDigestHex);
    members["approved"] = "[]";

    expectOutcome(bodyOf(members), SiteApprovalOutcome::NotListed);
}

// uses-cert: stamp GOLD 5CF9-B57E-B048-A65B
TEST(SiteApproval, AManifestOfAnotherReleaseApprovesNothing)
{
    const auto invalid = SiteApprovalOutcome::ManifestInvalid;

    expectOutcomeWith("board", jsonText("digiradio-v1"), invalid);
    expectOutcomeWith("project", jsonText("digiradio_v2"), invalid);
    expectOutcomeWith("schema", "2", invalid);
    expectOutcomeWith(
        "url", jsonText("https://example.org/firmware/v2/a.bin"), invalid);
    expectOutcomeWith(
        "url", jsonText("https://digiradio.michelebigi.it/a.bin"), invalid);
    expectOutcomeWith(
        "approved", "[" + jsonText(api_test::kUpperDigestHex) + "]",
        invalid);
    expectOutcomeWith("sha256", jsonText(api_test::kUpperDigestHex),
                      invalid);
}

// uses-cert: stamp GOLD 82A1-B7A4-757F-2932
TEST(SiteApproval, ABrokenOrTooLongManifestApprovesNothing)
{
    const auto invalid = SiteApprovalOutcome::ManifestInvalid;

    expectOutcome("", invalid);
    expectOutcome("{\"schema\":1,", invalid);
    expectOutcome("<html></html>", invalid);
    expectOutcome(paddedBody(api_test::kManifestBufferBytes - 1),
                  SiteApprovalOutcome::Approved);
    expectOutcome(paddedBody(api_test::kManifestBufferBytes), invalid);
}

// uses-cert: stamp GOLD FACD-1923-613E-04B9
TEST(SiteApproval, AFailedReadWithholdsAndSaysWhy)
{
    const BadRead rows[] = {
        {SiteFetchError::Unreachable, SiteApprovalOutcome::SiteUnreachable},
        {SiteFetchError::Redirected, SiteApprovalOutcome::SiteUnreachable},
        {SiteFetchError::HttpStatus, SiteApprovalOutcome::SiteUnreachable},
        {SiteFetchError::Timeout, SiteApprovalOutcome::SiteUnreachable},
        {SiteFetchError::TooLarge, SiteApprovalOutcome::ManifestInvalid}};

    for (const BadRead& row : rows) {
        Rig rig;
        rig.site.body = bodyOf(approvingMembers());
        rig.site.failure = row.error;

        EXPECT_EQ(rig.ask(), ApprovalVerdict::Withheld);
        EXPECT_EQ(rig.approval.outcome(), row.outcome);
    }
}
