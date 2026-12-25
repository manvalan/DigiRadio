// uses-cert: stamp-file GOLD B54E-C547-31FA-5645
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
// uses-cert: stamp GOLD CCCF-1063-47F1-07D6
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
    boot_test::SafeFake safe_;
    boot_test::UpdateFake update_;
    boot::MirrorStatusCell status_;
    boot::SafeNetworkMirrorJob job_{
        {link_, station_.joined, station_.linked, safe_, safe_, update_,
         status_}};
};

}  // namespace

// uses-cert: stamp GOLD BE91-FC32-648C-0211
TEST_F(SafeNetworkMirrorJobFixture, CopiesAfterThirtySecondsAndNotBefore)
{
    tickAt(kStart);
    tickAt(boot_test::kExpectedSettle - Delay{1});
    EXPECT_EQ(safe_.state.writes, 0);
    EXPECT_EQ(safe_.state.reads, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::NotSettled);

    tickAt(boot_test::kExpectedSettle);

    EXPECT_EQ(safe_.state.writes, 1);
    EXPECT_EQ(status_.get(), MirrorOutcome::Copied);
    ASSERT_TRUE(safe_.state.stored.has_value());
    EXPECT_EQ(safe_.state.stored->ssid(), "home");
}

// uses-cert: stamp GOLD BE78-41CD-4B66-D175
TEST_F(SafeNetworkMirrorJobFixture, ALinkThatIsDownWritesNothingForHours)
{
    link_.loseNetwork();

    tickAt(kStart);
    tickAt(boot_test::kExpectedSettle);
    tickAt(boot_test::kHoursOfUptime);

    EXPECT_EQ(safe_.state.writes, 0);
    EXPECT_EQ(safe_.state.reads, 0);
}

/// A refused connect leaves the record empty, whatever the link does.
// uses-cert: stamp GOLD 5723-53D4-2CAE-4C87
TEST_F(SafeNetworkMirrorJobFixture, ALinkWithNoAcceptedJoinWritesNothing)
{
    station_.joined.forget();

    settleFrom(kStart);

    EXPECT_EQ(safe_.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::NotSettled);
}

// uses-cert: stamp GOLD B914-8196-2A08-7CE6
TEST_F(SafeNetworkMirrorJobFixture, ADropStartsTheCountAgain)
{
    tickAt(kStart);
    link_.loseNetwork();
    tickAt(boot_test::kBeforeSettle);
    link_.joinNetwork();

    tickAt(boot_test::kBeforeSettle);
    tickAt(boot_test::kExpectedSettle);
    EXPECT_EQ(safe_.state.writes, 0);

    tickAt(boot_test::kBeforeSettle + boot_test::kExpectedSettle);
    EXPECT_EQ(safe_.state.writes, 1);
}

// uses-cert: stamp GOLD B6F4-E0CC-DB00-8805
TEST_F(SafeNetworkMirrorJobFixture, ANewJoinStartsTheCountAgain)
{
    tickAt(kStart);
    station_.join(network("other"));

    tickAt(boot_test::kBeforeSettle);
    tickAt(boot_test::kExpectedSettle);
    EXPECT_EQ(safe_.state.writes, 0);

    tickAt(boot_test::kBeforeSettle + boot_test::kExpectedSettle);
    ASSERT_TRUE(safe_.state.stored.has_value());
    EXPECT_EQ(safe_.state.stored->ssid(), "other");
}

// uses-cert: stamp GOLD E30B-AA0B-942B-BC99
TEST_F(SafeNetworkMirrorJobFixture, TheSameNetworkIsNotWrittenAgain)
{
    safe_.state.stored = network("home");

    settleFrom(kStart);

    EXPECT_EQ(safe_.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::SameAlready);
}

// uses-cert: stamp GOLD 84FE-BB48-7D16-E1B1
TEST_F(SafeNetworkMirrorJobFixture, AChangedPasswordIsWritten)
{
    safe_.state.stored = network("home", "password-b");

    settleFrom(kStart);

    EXPECT_EQ(safe_.state.writes, 1);
    EXPECT_EQ(status_.get(), MirrorOutcome::Copied);
}

// uses-cert: stamp GOLD E58C-DD79-80B6-DDF1
TEST_F(SafeNetworkMirrorJobFixture, NothingIsWrittenDuringAnUpdate)
{
    update_.busy = true;
    settleFrom(kStart);
    EXPECT_EQ(safe_.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::OtaInProgress);

    update_.busy = false;
    tickAt(boot_test::kExpectedSettle + Delay{1});

    EXPECT_EQ(safe_.state.writes, 1);
    EXPECT_EQ(status_.get(), MirrorOutcome::Copied);
}

// uses-cert: stamp GOLD DC83-3B0F-B3DD-43EB
TEST_F(SafeNetworkMirrorJobFixture, ANameTheSafeImageWouldCutIsNotWritten)
{
    station_.join(network(std::string(boot_test::kLongestSafeSsid + 1, 'a')));

    settleFrom(kStart);

    EXPECT_EQ(safe_.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::SsidTooLong);
}

// uses-cert: stamp GOLD 5725-CE82-F269-9C4E
TEST_F(SafeNetworkMirrorJobFixture, AfterAFailedWriteItWritesNoMore)
{
    safe_.state.failure = boot::MirrorError::WriteFailed;
    settleFrom(kStart);
    EXPECT_EQ(status_.get(), MirrorOutcome::StoreFailed);
    safe_.state.failure.reset();

    for (int drop = 1; drop <= boot_test::kDrops; ++drop) {
        link_.loseNetwork();
        tickAt(boot_test::kExpectedSettle * (2 * drop));
        link_.joinNetwork();
        settleFrom(boot_test::kExpectedSettle * (2 * drop) + Delay{1});
    }

    EXPECT_EQ(safe_.state.writes, 1);
    EXPECT_EQ(status_.get(), MirrorOutcome::StoreFailed);
}

// uses-cert: stamp GOLD 36CB-FDCC-250C-8DD3
TEST_F(SafeNetworkMirrorJobFixture, AWriteThatDoesNotReadBackHasFailed)
{
    safe_.state.sticks = false;

    settleFrom(kStart);

    EXPECT_EQ(status_.get(), MirrorOutcome::StoreFailed);
}

/// One compare read and one read back, however long the link holds.
// uses-cert: stamp GOLD 9C45-390D-A03C-41B2
TEST_F(SafeNetworkMirrorJobFixture, ASettledLinkIsReadAndWrittenOnce)
{
    settleFrom(kStart);

    for (int round = 1; round <= boot_test::kManyTicks; ++round) {
        tickAt(boot_test::kExpectedSettle + Delay{round});
    }

    EXPECT_EQ(safe_.state.writes, 1);
    EXPECT_EQ(safe_.state.reads, 2);
}

/// The record names a network the station is not associated with: it is not
/// proven, and the count starts when the link carries it.
// uses-cert: stamp GOLD D324-765C-4B19-93D6
TEST_F(SafeNetworkMirrorJobFixture, ALinkThatCarriesAnotherNetworkCopiesNothing)
{
    station_.joined.keep(network("other"), boot::LinkAtJoin::Down);

    settleFrom(kStart);

    EXPECT_EQ(safe_.state.writes, 0);
    EXPECT_EQ(safe_.state.reads, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::NotSettled);

    station_.linked.ssid = "other";
    settleFrom(boot_test::kExpectedSettle + Delay{1});

    ASSERT_TRUE(safe_.state.stored.has_value());
    EXPECT_EQ(safe_.state.stored->ssid(), "other");
}
