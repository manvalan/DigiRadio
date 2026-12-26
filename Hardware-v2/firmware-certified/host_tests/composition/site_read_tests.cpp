// uses-cert: stamp-file GOLD F13F-136F-2DDA-8411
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

// uses-cert: stamp GOLD 4E9B-18BC-D8E2-5B45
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

// uses-cert: stamp GOLD CAF5-C351-BF63-003B
TEST(SiteReadJob, ABadManifestIsReadOnce)
{
    JobRig rig;
    rig.site.body = "{}";

    rig.job.run();
    rig.job.run();

    EXPECT_EQ(rig.job.outcome(), SiteApprovalOutcome::ManifestInvalid);
    EXPECT_EQ(rig.site.asked.times, 1);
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

// uses-cert: stamp GOLD EAF5-DEB0-A8A6-F77D
TEST(SiteReadSchedule, TheFirstTurnSubmits)
{
    const composition::SiteReadSchedule schedule;

    EXPECT_EQ(schedule.turnAt(kStart, SiteApprovalOutcome::NotChecked),
              SiteReadTurn::Submit);
}

// uses-cert: stamp GOLD 4C0B-3C1F-B3CE-D833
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

// uses-cert: stamp GOLD DC57-5AD6-D9DE-19DE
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
