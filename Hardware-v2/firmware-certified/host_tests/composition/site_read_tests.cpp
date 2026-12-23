// uses-cert: stamp-file GOLD D5CA-C38E-8E60-065D
/// @file
/// The read of the release site as a background job: its cell, its schedule
/// and the periodic work that submits it.

#include <gtest/gtest.h>

#include <thread>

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
// uses-cert: stamp GOLD A607-3C72-9E94-0247
void listIn(JobRig& rig, std::string_view hex)
{
    rig.site.body = composition_test::manifestApproving(hex);
}

// uses-cert: stamp GOLD FED5-8FF8-BB1F-8C48
TEST(SiteReadJob, NothingIsApprovedBeforeTheReadAndNothingIsAsked)
{
    JobRig rig;
    listIn(rig, api_test::kDigestHex);

    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Withheld);
    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::NotChecked);
    EXPECT_EQ(rig.site.asked.times, 0);
}

// uses-cert: stamp GOLD E735-581B-3A19-5956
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

// uses-cert: stamp GOLD 25B6-D348-5A33-BEA2
TEST(SiteReadJob, AnImageNotListedIsReadOnce)
{
    JobRig rig;
    listIn(rig, api_test::kOtherDigestHex);

    rig.job.run();
    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::NotListed);
    EXPECT_EQ(rig.job.approvalOf(listedDigest()), ApprovalVerdict::Withheld);
    EXPECT_EQ(rig.site.asked.times, 1);
}

// uses-cert: stamp GOLD 4897-7CEC-A0E9-66C5
TEST(SiteReadJob, ABadManifestIsReadOnce)
{
    JobRig rig;
    rig.site.body = "{}";

    rig.job.run();
    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::ManifestInvalid);
    EXPECT_EQ(rig.site.asked.times, 1);
}

// uses-cert: stamp GOLD 3DC9-AE9F-8EA6-74D6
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

// uses-cert: stamp GOLD 8A09-35AD-5D46-C59A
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
// uses-cert: stamp GOLD 9F35-F1EC-0495-BEEE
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

// uses-cert: stamp GOLD 2B58-38DB-78A9-6CB2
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

// uses-cert: stamp GOLD 97F9-446C-AC20-EC96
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

// uses-cert: stamp GOLD 5894-F113-3184-B0EE
TEST(SiteReadSchedule, TheFirstTurnSubmits)
{
    const composition::SiteReadSchedule schedule;

    EXPECT_EQ(schedule.turnAt(kStart, SiteApprovalOutcome::NotChecked),
              SiteReadTurn::Submit);
}

// uses-cert: stamp GOLD A28D-090F-EAB0-318B
TEST(SiteReadSchedule, ADefinitiveOutcomeEndsTheReads)
{
    const composition::SiteReadSchedule schedule;
    const auto later = kStart + composition_test::kLongAfter;

    for (const auto ended : {SiteApprovalOutcome::Approved,
                             SiteApprovalOutcome::NotListed,
                             SiteApprovalOutcome::ManifestInvalid}) {
        EXPECT_EQ(schedule.turnAt(later, ended), SiteReadTurn::Wait);
    }
}

// uses-cert: stamp GOLD 1DB6-26AD-71C6-05ED
TEST(SiteReadSchedule, AnUnreachableSiteWaitsLongerThenEveryQuarter)
{
    composition::SiteReadSchedule schedule;
    const auto unreachable = SiteApprovalOutcome::SiteUnreachable;
    auto now = kStart;

    for (const auto wait : kExpectedWaits) {
        schedule.submitted(now);
        const auto due = now + wait;
        EXPECT_EQ(schedule.turnAt(due - core::Delay<core::ms>{1},
                                  unreachable),
                  SiteReadTurn::Wait);
        EXPECT_EQ(schedule.turnAt(due, unreachable), SiteReadTurn::Submit);
        now = due;
    }
}

/// The periodic work over the fakes.
// uses-cert: stamp GOLD EB56-A151-F6BF-FA55
class SiteReadPeriodicTest : public ::testing::Test {
protected:
    JobRig rig;
    composition_test::FakeImageState image;
    composition_test::FakeStation station;
    composition_test::FakeJobSlot slot;
    composition::SiteReadPeriodic work{{image, station, slot, rig.job}};
};

// uses-cert: stamp GOLD 6AEC-9CC8-5DB4-5B11
TEST_F(SiteReadPeriodicTest, AConfirmedImageAsksNothing)
{
    image.state = boot::BootImageState::Valid;

    work.tick(kStart);

    EXPECT_EQ(slot.taken, 0);
}

// uses-cert: stamp GOLD 69ED-62D0-5447-0233
TEST_F(SiteReadPeriodicTest, NothingIsSubmittedBeforeTheNetworkIsUp)
{
    station.address.clear();
    work.tick(kStart);
    EXPECT_EQ(slot.taken, 0);
    station.address = "192.168.1.20";

    work.tick(kStart + composition_test::kNextTurn);

    EXPECT_EQ(slot.taken, 1);
}

// uses-cert: stamp GOLD FEBC-6BAB-886E-AEC0
TEST_F(SiteReadPeriodicTest, ABusyWorkerIsAskedAgainAtTheNextTurn)
{
    slot.answer = std::unexpected(api::PortFailure::Busy);
    work.tick(kStart);
    slot.answer = {};

    work.tick(kStart + composition_test::kNextTurn);

    EXPECT_EQ(slot.taken, 1);
}

// uses-cert: stamp GOLD 174E-49CA-8DBA-4761
TEST_F(SiteReadPeriodicTest, TheNextReadComesAfterTheFirstWait)
{
    rig.site.failure = api::SiteFetchError::Unreachable;
    work.tick(kStart);
    work.tick(kStart + composition_test::kNextTurn);
    EXPECT_EQ(slot.taken, 1);

    work.tick(kStart + kExpectedWaits.front());

    EXPECT_EQ(slot.taken, 2);
}

}  // namespace
