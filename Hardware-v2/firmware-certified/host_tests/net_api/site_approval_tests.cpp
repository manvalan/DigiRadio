// uses-cert: stamp-file GOLD 6B56-4CA9-1D92-9A21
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
// uses-cert: stamp GOLD 74C4-2FC6-32C2-7939
Members approvingMembers()
{
    Members members = goodMembers();
    members["sha256"] = jsonText(api_test::kOtherDigestHex);
    members["approved"] = "[" + jsonText(api_test::kDigestHex) + "]";
    return members;
}

/// A good manifest padded to the given number of bytes.
// uses-cert: stamp GOLD 68A5-C512-1CDC-AE30
std::string paddedBody(std::size_t bytes)
{
    std::string body = bodyOf(approvingMembers());
    return body + std::string(bytes - body.size(), ' ');
}

// uses-cert: stamp GOLD D269-B53E-DAD3-9993
struct Rig {
    api_test::FakeSiteFetch site;
    api::SiteApproval approval{
        site, {api::BoardModel::DigiRadioV2,
               *api::ProjectName::make(api::kReleaseProjectName)}};

        // uses-cert: stamp GOLD 4C8E-1881-24C5-A163
        ApprovalVerdict ask()
    {
        const auto image =
            *api::ImageDigest::fromHex(api_test::kDigestHex);
        return approval.approvalOf(image.digest());
    }
};

/// Asks over a body and expects the outcome, and the verdict it means.
// uses-cert: stamp GOLD 3FB6-EC26-4F91-9621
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
// uses-cert: stamp GOLD 22A8-375D-DB2D-0BED
void expectOutcomeWith(const std::string& name, const std::string& value,
                       SiteApprovalOutcome outcome)
{
    Members members = approvingMembers();
    members[name] = value;
    expectOutcome(bodyOf(members), outcome);
}

// uses-cert: stamp GOLD 9E31-4262-B2DF-44EC
struct BadRead {
    SiteFetchError error;
    SiteApprovalOutcome outcome;
};

}  // namespace

// uses-cert: stamp GOLD 39CB-E0D9-20CD-D250
TEST(SiteApproval, NothingIsCheckedBeforeTheFirstQuestion)
{
    Rig rig;

    EXPECT_EQ(rig.approval.outcome(), SiteApprovalOutcome::NotChecked);
}

// uses-cert: stamp GOLD BB01-F66F-731D-73D7
TEST(SiteApproval, ReadsTheFixedManifestWithRoomForOneByteTooMany)
{
    Rig rig;
    rig.site.body = bodyOf(approvingMembers());

    EXPECT_EQ(rig.ask(), ApprovalVerdict::Approved);
    EXPECT_EQ(rig.site.asked.url, api::kManifestUrl);
    EXPECT_EQ(rig.site.asked.capacity, api_test::kManifestBufferBytes);
}

// uses-cert: stamp GOLD E8B1-4F36-1768-22D9
TEST(SiteApproval, ApprovesOnlyAListedDigest)
{
    expectOutcome(bodyOf(approvingMembers()), SiteApprovalOutcome::Approved);
    expectOutcomeWith("approved",
                      "[" + jsonText(api_test::kOtherDigestHex) + "]",
                      SiteApprovalOutcome::NotListed);
    expectOutcomeWith("approved", "[]", SiteApprovalOutcome::NotListed);
}

// uses-cert: stamp GOLD 5A07-8826-968F-9B74
TEST(SiteApproval, TheFileDigestIsNoApproval)
{
    Members members = approvingMembers();
    members["sha256"] = jsonText(api_test::kDigestHex);
    members["approved"] = "[]";

    expectOutcome(bodyOf(members), SiteApprovalOutcome::NotListed);
}

// uses-cert: stamp GOLD B281-3C54-D364-EC1D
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

// uses-cert: stamp GOLD 482B-BFBF-BC2E-C4F7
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

// uses-cert: stamp GOLD 7C0E-ADE5-9A42-7523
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
