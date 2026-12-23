// uses-cert: stamp-file GOLD 1601-B58E-CCB0-DEE3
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
// uses-cert: stamp GOLD 77ED-0852-C9F1-E7E5
struct BareRig {
    diag::FlashU3Check flash;
    FakeIdentity identity;
    diag::U3Watch watch{flash, identity};
};

// uses-cert: stamp GOLD 615E-AAE3-07E3-7A73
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

// uses-cert: stamp GOLD 2719-E2B5-7D58-89A0
TEST(U3WatchWithoutVolume, FailsWhenTheReadFails)
{
    BareRig rig;
    rig.identity.answer = std::unexpected{platform::PlatformError::Driver};
    rig.watch.booted(goodLook(), at(diag_test::kFirstReadAt));
    rig.watch.tick(at(diag_test::kAtRefresh));
    EXPECT_EQ(rig.flash.read().outcome, Outcome::Failed);
}

// uses-cert: stamp GOLD 9F86-A224-1C02-9249
TEST(U3WatchWithoutVolume, NeverReadsAfterAFailedBootLook)
{
    BareRig rig;
    rig.watch.booted(badLook(), at(diag_test::kFirstReadAt));
    rig.watch.tick(at(diag_test::kAtRefresh));
    EXPECT_EQ(rig.identity.count.reads, 0);
    expectReading(rig.flash, Outcome::Failed, "spi_error");
}

}  // namespace
