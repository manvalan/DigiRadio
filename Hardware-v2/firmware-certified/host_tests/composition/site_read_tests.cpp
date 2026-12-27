// uses-cert: stamp-file GOLD 9B1A-CB2E-1CE6-DD50
/// @file
/// The read of the release site as a background job: its cell, its schedule
/// and the periodic work that submits it.

#include <gtest/gtest.h>

#include <thread>

#include "../boot_shell/fake_esp_wifi_api.hpp"
#include "boot_shell/gated_wifi_api.hpp"
#include "boot_shell/wifi_station.hpp"
#include "composition/site_read_periodic.hpp"
#include "composition/site_read_schedule.hpp"
#include "site_read_fakes.hpp"
#include "site_read_test_constants.hpp"

namespace {

using api::SiteApprovalOutcome;
using boot::ApprovalVerdict;
using composition::SiteReadTurn;
using composition_test::JobRig;
using composition_test::kExpectedWaits;
using composition_test::listedDigest;

const core::Instant<core::ms> kStart{composition_test::kFirstTurn};

/// A job whose site answers with a manifest listing the given digest.
// uses-cert: stamp GOLD FAFB-8094-2C59-1AE6
void listIn(JobRig& rig, std::string_view hex)
{
    rig.site.body = composition_test::manifestApproving(hex);
}

// uses-cert: stamp GOLD F575-9D62-4AC1-2CB2
TEST(SiteReadJob, NothingIsApprovedBeforeTheReadAndNothingIsAsked)
{
    JobRig rig;
    listIn(rig, api_test::kDigestHex);

    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Withheld);
    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::NotChecked);
    EXPECT_EQ(rig.site.asked.times, 0);
}

// uses-cert: stamp GOLD CF08-9D45-0DE6-E340
TEST(SiteReadJob, AListedImageIsApprovedAndOnlyThatOne)
{
    JobRig rig;
    listIn(rig, api_test::kDigestHex);

    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::Approved);
    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Approved);
    EXPECT_EQ(rig.job.approvalOf(composition_test::otherDigest()),
              ApprovalVerdict::Withheld);
}

/// Changed by the v0.14.2 (elementi/sito-riletto-in-prova.md): an image
/// not listed was read once per boot, so a manifest uploaded a few seconds
/// later was never seen. Every run now reads again.
// uses-cert: stamp GOLD B8A9-EAEB-4F82-9642
TEST(SiteReadJob, AnImageNotListedIsReadAgain)
{
    JobRig rig;
    listIn(rig, api_test::kOtherDigestHex);

    rig.job.run();
    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::NotListed);
    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Withheld);
    EXPECT_EQ(rig.site.asked.times, 2);
}

/// Changed by the v0.14.2 for the same reason: a manifest read half
/// uploaded is read again.
// uses-cert: stamp GOLD E64B-DB93-D2E2-6A41
TEST(SiteReadJob, ABadManifestIsReadAgain)
{
    JobRig rig;
    rig.site.body = "{}";

    rig.job.run();
    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::ManifestInvalid);
    EXPECT_EQ(rig.site.asked.times, 2);
}

/// The case of board 1 on 26/12: the manifest came after the first read.
// uses-cert: stamp GOLD 60CA-243A-9335-1D8D
TEST(SiteReadJob, AManifestUploadedLateGivesTheYes)
{
    JobRig rig;
    listIn(rig, api_test::kOtherDigestHex);
    rig.job.run();
    listIn(rig, api_test::kDigestHex);

    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::Approved);
    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Approved);
}

/// The case of board 3 on 26/12: the release came during the trial.
// uses-cert: stamp GOLD ECB8-FB14-D802-BF5B
TEST(SiteReadJob, AReleaseDuringTheTrialIsSeen)
{
    JobRig rig;
    listIn(rig, api_test::kDigestHex);
    rig.job.run();
    rig.site.body = composition_test::manifestReleasing(api_test::kDigestHex);

    rig.job.run();

    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Released);
}

/// A withdrawn image is listed no more: the yes is taken back.
// uses-cert: stamp GOLD 58A6-C931-1F94-15C7
TEST(SiteReadJob, AWithdrawnImageLosesTheYes)
{
    JobRig rig;
    rig.site.body = composition_test::manifestReleasing(api_test::kDigestHex);
    rig.job.run();
    listIn(rig, api_test::kOtherDigestHex);

    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::NotListed);
    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Withheld);
}

/// A release taken back to approved only.
// uses-cert: stamp GOLD 0DA3-0F92-CDFA-B47C
TEST(SiteReadJob, AReleaseTakenBackLeavesTheApproval)
{
    JobRig rig;
    rig.site.body = composition_test::manifestReleasing(api_test::kDigestHex);
    rig.job.run();
    listIn(rig, api_test::kDigestHex);

    rig.job.run();

    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Approved);
}

/// The network says nothing about the manifest.
// uses-cert: stamp GOLD 7800-3F91-A615-B9B9
TEST(SiteReadJob, AnUnreachableSiteKeepsTheLastAnswer)
{
    JobRig rig;
    rig.site.body = composition_test::manifestReleasing(api_test::kDigestHex);
    rig.job.run();
    rig.site.failure = api::SiteFetchError::Timeout;

    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::Released);
    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Released);
}

/// A broken manifest is no yes, even after one (Architetto, 26/12 12:25).
// uses-cert: stamp GOLD 6B1C-8827-8999-E3FD
TEST(SiteReadJob, ABrokenManifestAfterAYesIsNoYes)
{
    JobRig rig;
    listIn(rig, api_test::kDigestHex);
    rig.job.run();
    rig.site.body = "{}";

    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::ManifestInvalid);
    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Withheld);
}

// uses-cert: stamp GOLD 9742-B21C-166F-7421
TEST(SiteReadJob, AnUnreachableSiteIsReadAgain)
{
    JobRig rig;
    rig.site.failure = api::SiteFetchError::Timeout;
    rig.job.run();
    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::SiteUnreachable);
    rig.site.failure.reset();
    listIn(rig, api_test::kDigestHex);

    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::Approved);
    EXPECT_EQ(rig.site.asked.times, 2);
}

// uses-cert: stamp GOLD DDEA-B5C2-F626-2138
TEST(SiteReadJob, ADigestThatCanNotBeReadAsksNothing)
{
    JobRig rig;
    rig.image.digest = std::unexpected(boot::BootError::SlotReadFailed);

    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::NotChecked);
    EXPECT_EQ(rig.site.asked.times, 0);
}

/// The running image does not change during a boot, so the digest of the
/// first read is the one asked about again: a whole image is hashed once.
// uses-cert: stamp GOLD 9F79-555B-8CC8-D54E
TEST(SiteReadJob, TheDigestOfTheFirstReadIsKept)
{
    JobRig rig;
    rig.site.failure = api::SiteFetchError::Timeout;
    rig.job.run();
    rig.site.failure.reset();
    rig.image.digest = composition_test::otherDigest();
    listIn(rig, api_test::kDigestHex);

    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::Approved);
    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Approved);
}

// uses-cert: stamp GOLD B9C5-28A4-D795-479D
TEST(SiteReadJob, ADigestThatCanNotBeReadIsReadAgain)
{
    JobRig rig;
    rig.image.digest = std::unexpected(boot::BootError::SlotReadFailed);
    rig.job.run();
    rig.image.digest = listedDigest();
    listIn(rig, api_test::kDigestHex);

    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::Approved);
}

/// The answer changes at every run while another thread reads the cell.
// uses-cert: stamp GOLD 5ED6-D083-8067-B6ED
TEST(SiteReadJob, TheCellIsReadWhileTheAnswerChanges)
{
    JobRig rig;
    std::thread reader([&rig] {
        for (int read = 0; read < composition_test::kCellReads; ++read) {
            static_cast<void>(rig.job.approvalOf(listedDigest()));
        }
    });

    for (int run = 0; run < composition_test::kAnswerChanges; ++run) {
        listIn(rig, run % 2 == 0 ? api_test::kDigestHex
                                 : api_test::kOtherDigestHex);
        rig.job.run();
    }
    reader.join();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::Approved);
}

// uses-cert: stamp GOLD A551-E064-5768-6BD6
TEST(SiteReadJob, TheCellIsReadWhileTheJobRuns)
{
    JobRig rig;
    listIn(rig, api_test::kDigestHex);
    std::thread reader([&rig] {
        for (int read = 0; read < composition_test::kCellReads; ++read) {
            static_cast<void>(rig.job.approvalOf(listedDigest()));
        }
    });

    rig.job.run();
    reader.join();

    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Approved);
}

// uses-cert: stamp GOLD 9420-5CA5-1420-013F
TEST(SiteReadSchedule, TheFirstTurnSubmits)
{
    const composition::SiteReadSchedule schedule;

    EXPECT_EQ(schedule.turnAt(kStart), SiteReadTurn::Submit);
}

/// Changed by the v0.14.2: an answer of the site ended the reads of the
/// boot, so a late manifest or a withdrawal was never seen. Now only the
/// end of the trial ends them.
// uses-cert: stamp GOLD 834F-6697-505A-BD43
TEST(SiteReadSchedule, AnAnswerDoesNotEndTheReads)
{
    composition::SiteReadSchedule schedule;
    schedule.submitted(kStart);

    EXPECT_EQ(schedule.turnAt(kStart + composition_test::kLongAfter),
              SiteReadTurn::Submit);
}

// uses-cert: stamp GOLD F79C-89CD-DEED-2039
TEST(SiteReadSchedule, TheReadsWaitLongerThenEveryHour)
{
    composition::SiteReadSchedule schedule;
    auto now = kStart;

    for (const auto wait : kExpectedWaits) {
        schedule.submitted(now);
        const auto due = now + wait;
        EXPECT_EQ(schedule.turnAt(due - core::Delay<core::ms>{1}),
                  SiteReadTurn::Wait);
        EXPECT_EQ(schedule.turnAt(due), SiteReadTurn::Submit);
        now = due;
    }
}

/// The periodic work over the fakes.
// uses-cert: stamp GOLD B62E-BEFA-6974-B4C4
class SiteReadPeriodicTest : public ::testing::Test {
protected:
    JobRig rig;
    composition_test::FakeImageState image;
    composition_test::FakeStation station;
    composition_test::FakeJobSlot slot;
    composition::SiteReadPeriodic work{{image, station, slot, rig.job}};
};

// uses-cert: stamp GOLD 82E1-8294-B95B-88A3
TEST_F(SiteReadPeriodicTest, AConfirmedImageAsksNothing)
{
    image.state = boot::BootImageState::Valid;

    work.tick(kStart);

    EXPECT_EQ(slot.taken, 0);
}

// uses-cert: stamp GOLD B0C0-65F0-D9B2-0F43
TEST_F(SiteReadPeriodicTest, NothingIsSubmittedBeforeTheNetworkIsUp)
{
    station.address.clear();
    work.tick(kStart);
    EXPECT_EQ(slot.taken, 0);
    station.address = "192.168.1.20";

    work.tick(kStart + composition_test::kNextTurn);

    EXPECT_EQ(slot.taken, 1);
}

// uses-cert: stamp GOLD 3261-F27A-0F16-CCFB
TEST_F(SiteReadPeriodicTest, ABusyWorkerIsAskedAgainAtTheNextTurn)
{
    slot.answer = std::unexpected(api::PortFailure::Busy);
    work.tick(kStart);
    slot.answer = {};

    work.tick(kStart + composition_test::kNextTurn);

    EXPECT_EQ(slot.taken, 1);
}

/// A busy worker does not move the schedule on.
// uses-cert: stamp GOLD 7BB9-734C-27BB-8DDD
TEST_F(SiteReadPeriodicTest, ABusyWorkerKeepsTheWait)
{
    work.tick(kStart);
    slot.answer = std::unexpected(api::PortFailure::Busy);
    work.tick(kStart + kExpectedWaits.front());
    slot.answer = {};

    work.tick(kStart + kExpectedWaits.front() + composition_test::kNextTurn);

    EXPECT_EQ(slot.taken, 2);
}

/// An approved image is still read: its release may come later.
// uses-cert: stamp GOLD 8F8A-FB63-E147-0679
TEST_F(SiteReadPeriodicTest, AnApprovedImageIsReadAgain)
{
    work.tick(kStart);
    rig.job.run();

    work.tick(kStart + kExpectedWaits.front());

    EXPECT_EQ(slot.taken, 2);
}

/// Once confirmed, the image asks nothing more.
// uses-cert: stamp GOLD 688F-1CC2-65BB-820B
TEST_F(SiteReadPeriodicTest, TheReadsEndWithTheTrial)
{
    work.tick(kStart);
    image.state = boot::BootImageState::Valid;

    work.tick(kStart + composition_test::kLongAfter);

    EXPECT_EQ(slot.taken, 1);
}

// uses-cert: stamp GOLD 6A21-8394-2F98-51E4
TEST_F(SiteReadPeriodicTest, TheNextReadComesAfterTheFirstWait)
{
    rig.site.failure = api::SiteFetchError::Unreachable;
    work.tick(kStart);
    work.tick(kStart + composition_test::kNextTurn);
    EXPECT_EQ(slot.taken, 1);

    work.tick(kStart + kExpectedWaits.front());

    EXPECT_EQ(slot.taken, 2);
}

/// The chain of the board: the station of the board, over its gated seam,
/// reads down with the stack down, so nothing asks the site.
// uses-cert: stamp GOLD 63EE-2B19-E1B9-CAC8
TEST_F(SiteReadPeriodicTest, NoReadWithStackDown)
{
    boot_shell_test::FakeEspWifiApi driver;
    driver.setAddress(station.address);
    boot_shell::GatedWifiApi api{driver};
    boot::NetworkStackStatusCell stack;
    api.watch(stack);
    boot_shell::ScanTurn turn;
    boot_shell::WifiStation gated{api, turn};
    composition::SiteReadPeriodic chained{{image, gated, slot, rig.job}};
    for (const auto down : {boot::NetworkStackStatus::Failed,
                            boot::NetworkStackStatus::Retrying}) {
        stack.set(down);
        chained.tick(kStart);
    }
    EXPECT_EQ(rig.site.asked.times, 0);
    EXPECT_EQ(driver.addressAsks, 0U);

    stack.set(boot::NetworkStackStatus::Started);
    chained.tick(kStart);

    EXPECT_EQ(rig.site.asked.times, 1);
}

}  // namespace
