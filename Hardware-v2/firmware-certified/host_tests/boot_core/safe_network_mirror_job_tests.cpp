// uses-cert: stamp-file GOLD 9C88-883F-63FB-FB50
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
// uses-cert: stamp GOLD EB59-F486-B58F-BD6E
boot::WifiCredentials network(const std::string& ssid,
                              const char* password = "password-a")
{
    return *boot::WifiCredentials::create(ssid, password);
}

/// The job over fakes, with a station that joined "home" and is online.
// uses-cert: stamp GOLD CC99-D122-CF8E-97DB
class SafeNetworkMirrorJobFixture : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 5454-739F-9972-20A9
    SafeNetworkMirrorJobFixture()
    {
        link_.joinNetwork();
        joined_.keep(network("home"));
    }

    /// Ticks the job at this distance from the boot.
    // uses-cert: stamp GOLD 6F70-E343-AFF9-A514
    void tickAt(Delay sinceBoot) { job_.tick(at(sinceBoot)); }

    /// Starts the count at the instant and ticks again once it is over.
    // uses-cert: stamp GOLD 8CC2-F7E4-2BF0-88B6
    void settleFrom(Delay start)
    {
        tickAt(start);
        tickAt(start + boot_test::kExpectedSettle);
    }

    fakes::CallLog log_;
    fakes::FakeWifi link_{log_};
    boot::JoinedNetworkRecord joined_;
    boot_test::SafeFake safe_;
    boot_test::UpdateFake update_;
    boot::MirrorStatusCell status_;
    boot::SafeNetworkMirrorJob job_{
        {link_, joined_, safe_, safe_, update_, status_}};
};

}  // namespace

// uses-cert: stamp GOLD 3A3E-CC9F-BB9D-B027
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

// uses-cert: stamp GOLD DAD9-42F2-734A-BB95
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
// uses-cert: stamp GOLD 625A-AF91-9369-56B5
TEST_F(SafeNetworkMirrorJobFixture, ALinkWithNoAcceptedJoinWritesNothing)
{
    joined_.forget();

    settleFrom(kStart);

    EXPECT_EQ(safe_.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::NotSettled);
}

// uses-cert: stamp GOLD FF93-3AAD-B64C-112A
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

// uses-cert: stamp GOLD 6C58-63A8-624E-70BE
TEST_F(SafeNetworkMirrorJobFixture, ANewJoinStartsTheCountAgain)
{
    tickAt(kStart);
    joined_.keep(network("other"));

    tickAt(boot_test::kBeforeSettle);
    tickAt(boot_test::kExpectedSettle);
    EXPECT_EQ(safe_.state.writes, 0);

    tickAt(boot_test::kBeforeSettle + boot_test::kExpectedSettle);
    ASSERT_TRUE(safe_.state.stored.has_value());
    EXPECT_EQ(safe_.state.stored->ssid(), "other");
}

// uses-cert: stamp GOLD 1BDC-96E2-A32B-8EB6
TEST_F(SafeNetworkMirrorJobFixture, TheSameNetworkIsNotWrittenAgain)
{
    safe_.state.stored = network("home");

    settleFrom(kStart);

    EXPECT_EQ(safe_.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::SameAlready);
}

// uses-cert: stamp GOLD 753C-0F21-177C-D823
TEST_F(SafeNetworkMirrorJobFixture, AChangedPasswordIsWritten)
{
    safe_.state.stored = network("home", "password-b");

    settleFrom(kStart);

    EXPECT_EQ(safe_.state.writes, 1);
    EXPECT_EQ(status_.get(), MirrorOutcome::Copied);
}

// uses-cert: stamp GOLD 5C7D-BBCC-9AA3-2329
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

// uses-cert: stamp GOLD 0949-CE21-B19F-9539
TEST_F(SafeNetworkMirrorJobFixture, ANameTheSafeImageWouldCutIsNotWritten)
{
    joined_.keep(network(std::string(boot_test::kLongestSafeSsid + 1, 'a')));

    settleFrom(kStart);

    EXPECT_EQ(safe_.state.writes, 0);
    EXPECT_EQ(status_.get(), MirrorOutcome::SsidTooLong);
}

// uses-cert: stamp GOLD C5C3-1741-01B8-B636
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

// uses-cert: stamp GOLD 2C56-BA2D-61FC-D3E3
TEST_F(SafeNetworkMirrorJobFixture, AWriteThatDoesNotReadBackHasFailed)
{
    safe_.state.sticks = false;

    settleFrom(kStart);

    EXPECT_EQ(status_.get(), MirrorOutcome::StoreFailed);
}

/// One compare read and one read back, however long the link holds.
// uses-cert: stamp GOLD 3098-44F0-48E5-B813
TEST_F(SafeNetworkMirrorJobFixture, ASettledLinkIsReadAndWrittenOnce)
{
    settleFrom(kStart);

    for (int round = 1; round <= boot_test::kManyTicks; ++round) {
        tickAt(boot_test::kExpectedSettle + Delay{round});
    }

    EXPECT_EQ(safe_.state.writes, 1);
    EXPECT_EQ(safe_.state.reads, 2);
}
