// uses-cert: stamp-file GOLD B1C5-A048-61BA-3FC9
/// @file
/// Tests of the job that copies the proven network: when it writes, and the
/// many cases in which it writes nothing.
#include <gtest/gtest.h>

#include <string>

#include "../instant_at.hpp"
#include "boot/safe_network_mirror_job.hpp"
#include "fakes_io.hpp"
#include "mirror_fakes.hpp"
#include "test_constants.hpp"

namespace {

using boot::MirrorOutcome;
using test_time::at;
using Delay = core::Delay<core::ms>;

constexpr Delay kStart{0};

/// A network with a password of the shortest length.
// uses-cert: stamp GOLD 409A-93D3-1CC5-6BAB
boot::WifiCredentials network(const std::string& ssid,
                              const char* password = "password-a")
{
    return *boot::WifiCredentials::create(ssid, password);
}

/// What the station accepted and what it is associated with.
// uses-cert: stamp GOLD BC18-4D96-8F48-767C
struct Joining {
    boot::JoinedNetworkRecord joined;
    boot_test::LinkedFake linked;

    /// The station accepts the network and associates with it.
    // uses-cert: stamp GOLD 9F0E-C749-445B-4AF6
    void join(const boot::WifiCredentials& accepted)
    {
        joined.keep(accepted, boot::LinkAtJoin::Down);
        linked.ssid = accepted.ssid();
    }
};

/// The job over fakes, with a station that joined "home" and is online.
// uses-cert: stamp GOLD B55E-C7AB-2C03-DD14
class SafeNetworkMirrorJobFixture : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 1722-CAE7-4E48-D5E9
    SafeNetworkMirrorJobFixture()
    {
        link_.joinNetwork();
        station_.join(network("home"));
    }

    /// Ticks the job at this distance from the boot.
    // uses-cert: stamp GOLD 063C-9A1C-0FC0-780B
    void tickAt(Delay sinceBoot) { job_.tick(at(sinceBoot)); }

    /// Starts the count at the instant and ticks again once it is over.
    // uses-cert: stamp GOLD 2CAA-2EF3-A8E6-6D39
    void settleFrom(Delay start)
    {
        tickAt(start);
        tickAt(start + boot_test::kExpectedSettle);
    }

    fakes::CallLog log_;
    fakes::FakeWifi link_{log_};
    Joining station_;
    boot_test::SafeStore store_;
    boot_test::UpdateFake update_;
    boot::MirrorStatusCell status_;
    boot::SafeNetworkMirrorJob job_{
        {link_, station_.joined, station_.linked,
         {store_.safe, store_.safe, store_.newer, store_.production},
         update_, status_}};
};

}  // namespace

// uses-cert: stamp GOLD 9FB4-7C26-E40A-988D
TEST_F(SafeNetworkMirrorJobFixture, CopiesAfterThirtySecondsAndNotBefore)
{
    tickAt(kStart);
    tickAt(boot_test::kExpectedSettle - Delay{1});
    EXPECT_EQ(store_.safe.state.writes, 0);
    EXPECT_EQ(store_.safe.state.reads, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::NotSettled);

    tickAt(boot_test::kExpectedSettle);

    EXPECT_EQ(store_.safe.state.writes, 1);
    EXPECT_EQ(status_.get(), MirrorOutcome::Copied);
    ASSERT_TRUE(store_.safe.state.stored.has_value());
    EXPECT_EQ(store_.safe.state.stored->ssid(), "home");
}

// uses-cert: stamp GOLD 7701-CB87-4976-6CC8
TEST_F(SafeNetworkMirrorJobFixture, ALinkThatIsDownWritesNothingForHours)
{
    link_.loseNetwork();

    tickAt(kStart);
    tickAt(boot_test::kExpectedSettle);
    tickAt(boot_test::kHoursOfUptime);

    EXPECT_EQ(store_.safe.state.writes, 0);
    EXPECT_EQ(store_.safe.state.reads, 0);
}

/// A refused connect leaves the record empty, whatever the link does.
// uses-cert: stamp GOLD 07B2-5BED-7A2C-B9D1
TEST_F(SafeNetworkMirrorJobFixture, ALinkWithNoAcceptedJoinWritesNothing)
{
    station_.joined.forget();

    settleFrom(kStart);

    EXPECT_EQ(store_.safe.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::NotSettled);
}

// uses-cert: stamp GOLD DC9F-EB57-19DC-711B
TEST_F(SafeNetworkMirrorJobFixture, ADropStartsTheCountAgain)
{
    tickAt(kStart);
    link_.loseNetwork();
    tickAt(boot_test::kBeforeSettle);
    link_.joinNetwork();

    tickAt(boot_test::kBeforeSettle);
    tickAt(boot_test::kExpectedSettle);
    EXPECT_EQ(store_.safe.state.writes, 0);

    tickAt(boot_test::kBeforeSettle + boot_test::kExpectedSettle);
    EXPECT_EQ(store_.safe.state.writes, 1);
}

// uses-cert: stamp GOLD F072-EBEC-6E0B-CAE3
TEST_F(SafeNetworkMirrorJobFixture, ANewJoinStartsTheCountAgain)
{
    tickAt(kStart);
    station_.join(network("other"));

    tickAt(boot_test::kBeforeSettle);
    tickAt(boot_test::kExpectedSettle);
    EXPECT_EQ(store_.safe.state.writes, 0);

    tickAt(boot_test::kBeforeSettle + boot_test::kExpectedSettle);
    ASSERT_TRUE(store_.safe.state.stored.has_value());
    EXPECT_EQ(store_.safe.state.stored->ssid(), "other");
}

// uses-cert: stamp GOLD F352-DA63-5413-BB36
TEST_F(SafeNetworkMirrorJobFixture, TheSameNetworkIsNotWrittenAgain)
{
    store_.safe.state.stored = network("home");

    settleFrom(kStart);

    EXPECT_EQ(store_.safe.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::SameAlready);
}

// uses-cert: stamp GOLD 3E78-CC43-44A0-78AE
TEST_F(SafeNetworkMirrorJobFixture, AChangedPasswordIsWritten)
{
    store_.safe.state.stored = network("home", "password-b");
    store_.newer.held = boot::ProductionNewer::Yes;

    settleFrom(kStart);

    EXPECT_EQ(store_.safe.state.writes, 1);
    EXPECT_EQ(status_.get(), MirrorOutcome::Copied);
}

// uses-cert: stamp GOLD 1FAB-64BC-F7CA-8CC0
TEST_F(SafeNetworkMirrorJobFixture, NothingIsWrittenDuringAnUpdate)
{
    update_.busy = true;
    settleFrom(kStart);
    EXPECT_EQ(store_.safe.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::OtaInProgress);

    update_.busy = false;
    tickAt(boot_test::kExpectedSettle + Delay{1});

    EXPECT_EQ(store_.safe.state.writes, 1);
    EXPECT_EQ(status_.get(), MirrorOutcome::Copied);
}

// uses-cert: stamp GOLD ED8E-755D-E7C8-CA5C
TEST_F(SafeNetworkMirrorJobFixture, ANameTheSafeImageWouldCutIsNotWritten)
{
    station_.join(network(std::string(boot_test::kLongestSafeSsid + 1, 'a')));

    settleFrom(kStart);

    EXPECT_EQ(store_.safe.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::SsidTooLong);
}

// uses-cert: stamp GOLD 7841-1189-1033-EAB5
TEST_F(SafeNetworkMirrorJobFixture, AfterAFailedWriteItWritesNoMore)
{
    store_.safe.state.failure = boot::MirrorError::WriteFailed;
    settleFrom(kStart);
    EXPECT_EQ(status_.get(), MirrorOutcome::StoreFailed);
    store_.safe.state.failure.reset();

    for (int drop = 1; drop <= boot_test::kDrops; ++drop) {
        link_.loseNetwork();
        tickAt(boot_test::kExpectedSettle * (2 * drop));
        link_.joinNetwork();
        settleFrom(boot_test::kExpectedSettle * (2 * drop) + Delay{1});
    }

    EXPECT_EQ(store_.safe.state.writes, 1);
    EXPECT_EQ(status_.get(), MirrorOutcome::StoreFailed);
}

// uses-cert: stamp GOLD 452B-BAE7-B1BB-22C2
TEST_F(SafeNetworkMirrorJobFixture, AWriteThatDoesNotReadBackHasFailed)
{
    store_.safe.state.sticks = false;

    settleFrom(kStart);

    EXPECT_EQ(status_.get(), MirrorOutcome::StoreFailed);
}

/// One compare read and one read back, however long the link holds.
// uses-cert: stamp GOLD A7A3-30E3-2B6E-1D83
TEST_F(SafeNetworkMirrorJobFixture, ASettledLinkIsReadAndWrittenOnce)
{
    settleFrom(kStart);

    for (int round = 1; round <= boot_test::kManyTicks; ++round) {
        tickAt(boot_test::kExpectedSettle + Delay{round});
    }

    EXPECT_EQ(store_.safe.state.writes, 1);
    EXPECT_EQ(store_.safe.state.reads, 2);
}

/// The record names a network the station is not associated with: it is not
/// proven, and the count starts when the link carries it.
// uses-cert: stamp GOLD B154-2E6A-F20F-99BD
TEST_F(SafeNetworkMirrorJobFixture, ALinkThatCarriesAnotherNetworkCopiesNothing)
{
    station_.joined.keep(network("other"), boot::LinkAtJoin::Down);

    settleFrom(kStart);

    EXPECT_EQ(store_.safe.state.writes, 0);
    EXPECT_EQ(store_.safe.state.reads, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::NotSettled);

    station_.linked.ssid = "other";
    settleFrom(boot_test::kExpectedSettle + Delay{1});

    ASSERT_TRUE(store_.safe.state.stored.has_value());
    EXPECT_EQ(store_.safe.state.stored->ssid(), "other");
}

/// The recovery may have written it after the last user save.
// uses-cert: stamp GOLD 7817-DB67-AC79-28D3
TEST_F(SafeNetworkMirrorJobFixture, AnotherSafeNetworkStaysWithoutTheMark)
{
    store_.safe.state.stored = network("recovery-net");

    settleFrom(kStart);

    EXPECT_EQ(store_.safe.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::SafeKept);
}

// uses-cert: stamp GOLD 126A-AFEE-3C14-0789
TEST_F(SafeNetworkMirrorJobFixture, ACopyClearsTheMark)
{
    store_.safe.state.stored = network("recovery-net");
    store_.newer.held = boot::ProductionNewer::Yes;

    settleFrom(kStart);

    EXPECT_EQ(store_.safe.state.writes, 1);
    EXPECT_EQ(store_.newer.held, boot::ProductionNewer::No);
}

// uses-cert: stamp GOLD B544-2F90-4F07-22F3
TEST_F(SafeNetworkMirrorJobFixture, AFailedCopyKeepsTheMark)
{
    store_.newer.held = boot::ProductionNewer::Yes;
    store_.safe.state.failure = boot::MirrorError::WriteFailed;

    settleFrom(kStart);

    EXPECT_EQ(store_.newer.held, boot::ProductionNewer::Yes);
}

/// A storage that cannot be read may hold a newer network.
// uses-cert: stamp GOLD 7D66-8789-CC7A-F429
TEST_F(SafeNetworkMirrorJobFixture, AnUnreadableSafeStoreIsNotOverwritten)
{
    store_.safe.state.unreadable = boot::CredError::StoreUnavailable;

    settleFrom(kStart);

    EXPECT_EQ(store_.safe.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::SafeKept);
}

/// A name with no password is nothing the recovery could join.
// uses-cert: stamp GOLD 9E09-9D8E-324F-12D0
TEST_F(SafeNetworkMirrorJobFixture, AHalfStoredNetworkCountsAsMissing)
{
    store_.safe.state.unreadable = boot::CredError::PassphraseMissing;

    settleFrom(kStart);

    EXPECT_EQ(store_.safe.state.writes, 1);
}

/// The user saved the network the safe namespace holds already: the mark has
/// nothing left to replace.
// uses-cert: stamp GOLD 23A7-5AFB-C3E6-CCAF
TEST_F(SafeNetworkMirrorJobFixture, TheSavedNetworkAlreadyHeldClearsTheMark)
{
    store_.safe.state.stored = network("home");
    store_.production.state.stored = network("home");
    store_.newer.held = boot::ProductionNewer::Yes;

    settleFrom(kStart);

    EXPECT_EQ(store_.newer.held, boot::ProductionNewer::No);
    EXPECT_EQ(store_.safe.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::SameAlready);
}

/// Joining the safe network says nothing about the one the user saved.
// uses-cert: stamp GOLD DE53-8115-C396-A5CF
TEST_F(SafeNetworkMirrorJobFixture, TheSafeNetworkThatIsNotSavedKeepsTheMark)
{
    store_.safe.state.stored = network("home");
    store_.production.state.stored = network("saved-net");
    store_.newer.held = boot::ProductionNewer::Yes;

    settleFrom(kStart);

    EXPECT_EQ(store_.newer.held, boot::ProductionNewer::Yes);
}

// uses-cert: stamp GOLD A6CB-992C-C803-FBCC
TEST_F(SafeNetworkMirrorJobFixture, AnUnreadableProductionStoreKeepsTheMark)
{
    store_.safe.state.stored = network("home");
    store_.production.state.unreadable = boot::CredError::StoreUnavailable;
    store_.newer.held = boot::ProductionNewer::Yes;

    settleFrom(kStart);

    EXPECT_EQ(store_.newer.held, boot::ProductionNewer::Yes);
}

/// Every boot joins the same network: no write of the mark for nothing.
// uses-cert: stamp GOLD D33F-1008-7CC3-1136
TEST_F(SafeNetworkMirrorJobFixture, AMarkThatIsNoIsNotWrittenAgain)
{
    store_.safe.state.stored = network("home");
    store_.production.state.stored = network("home");

    settleFrom(kStart);

    EXPECT_EQ(store_.newer.writes, 0);
}

// uses-cert: stamp GOLD 7059-F975-47AF-2DEF
TEST_F(SafeNetworkMirrorJobFixture, TheMarkIsNotWrittenDuringAnUpdate)
{
    store_.safe.state.stored = network("home");
    store_.production.state.stored = network("home");
    store_.newer.held = boot::ProductionNewer::Yes;
    update_.busy = true;

    settleFrom(kStart);

    EXPECT_EQ(store_.newer.writes, 0);
}
