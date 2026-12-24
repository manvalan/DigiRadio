// uses-cert: stamp-file GOLD F9FE-EA38-2BA3-C7BC
/// @file
/// Host tests of the watch of U3 in an image without a filesystem.

#include <gtest/gtest.h>

#include "diag_board/u3_watch.hpp"
#include "expect_reading.hpp"
#include "u3_watch_fakes.hpp"

namespace {

using diag::Outcome;
using diag_test::expectReading;
using u3_watch_test::at;
using u3_watch_test::badLook;
using u3_watch_test::FakeIdentity;
using u3_watch_test::goodLook;

/// The watch alone over its check and its chip.
// uses-cert: stamp GOLD 64E0-7287-416F-0156
struct BareRig {
    diag::FlashU3Check flash;
    FakeIdentity identity;
    diag::U3Watch watch{flash, identity};
};

// uses-cert: stamp GOLD C56E-CD71-32A7-1F95
TEST(U3WatchWithoutVolume, ReadsTheIdEveryPeriod)
{
    BareRig rig;
    rig.watch.booted(goodLook(), at(diag_test::kFirstReadAt));
    rig.watch.tick(at(diag_test::kBeforeRefresh));
    EXPECT_EQ(rig.identity.count.reads, 0);
    rig.watch.tick(at(diag_test::kAtRefresh));
    EXPECT_EQ(rig.identity.count.reads, 1);
    expectReading(rig.flash, Outcome::Passed, "ok C84018");
    EXPECT_EQ(rig.flash.read().takenAtMs, diag_test::kAtRefreshMs);
}

// uses-cert: stamp GOLD B5C2-345B-A57C-B3C5
TEST(U3WatchWithoutVolume, FailsWhenTheReadFails)
{
    BareRig rig;
    rig.identity.answer = std::unexpected{platform::PlatformError::Driver};
    rig.watch.booted(goodLook(), at(diag_test::kFirstReadAt));
    rig.watch.tick(at(diag_test::kAtRefresh));
    EXPECT_EQ(rig.flash.read().outcome, Outcome::Failed);
}

// uses-cert: stamp GOLD 11BE-78A5-70C6-4EE5
TEST(U3WatchWithoutVolume, NeverReadsAfterAFailedBootLook)
{
    BareRig rig;
    rig.watch.booted(badLook(), at(diag_test::kFirstReadAt));
    rig.watch.tick(at(diag_test::kAtRefresh));
    EXPECT_EQ(rig.identity.count.reads, 0);
    expectReading(rig.flash, Outcome::Failed, "spi_error");
}

}  // namespace
