// uses-cert: stamp-file GOLD B9AE-0039-0998-541B
/// @file
/// Host tests of the watch of U3 over the reader by hand, as composed.

#include <algorithm>

#include <gtest/gtest.h>

#include "diag_board/u3_watch.hpp"
#include "expect_reading.hpp"
#include "fake_u3_bit_bang.hpp"
#include "storage/u3_reader.hpp"
#include "u3_reader_test_constants.hpp"
#include "u3_watch_fakes.hpp"

namespace {

using diag::Outcome;
using diag_test::expectReading;
using u3_watch_test::at;

/// The watch over the reader over the pads, as main composes them.
// uses-cert: stamp GOLD 7CCD-A6CD-13F4-C929
struct HandRig {
    storage_test::FakeU3BitBang pins;
    storage::U3BitBangReader reader{pins};
    diag::FlashU3Check flash;
    diag::U3Watch watch{flash, reader};

    /// Makes U3 answer this ID, idle.
    // uses-cert: stamp GOLD BB90-E1FC-D660-4574
    void answer(const storage::JedecId& id)
    {
        pins.replies = {storage_test::kIdleStatus, id.manufacturer, id.type,
                        id.capacity};
    }

    /// The boot on a good part.
    // uses-cert: stamp GOLD 54CE-F71B-6039-5AF5
    void boot()
    {
        answer(storage_test::kBoardU3);
        watch.booted(reader.look(), at(diag_test::kFirstReadAt));
        pins.events.clear();
    }
};

// uses-cert: stamp GOLD 7B61-A19D-CF96-5C6D
TEST(U3WatchByHand, TheRereadGoesThroughThePads)
{
    HandRig rig;
    rig.boot();
    rig.answer(storage_test::kBoardU3);
    rig.watch.tick(at(diag_test::kAtRefresh));
    EXPECT_TRUE(std::ranges::contains(rig.pins.events, "out 9f"));
    EXPECT_EQ(rig.pins.events.back(), "park");
    expectReading(rig.flash, Outcome::Passed, "ok C84018");
}

// uses-cert: stamp GOLD 8EEF-78C7-28AF-1ED6
TEST(U3WatchByHand, AnotherIdStaysChanged)
{
    HandRig rig;
    rig.boot();
    rig.answer(storage_test::kBoardU7);
    rig.watch.tick(at(diag_test::kAtRefresh));
    expectReading(rig.flash, Outcome::Failed, "identity_changed");
    rig.answer(storage_test::kBoardU3);
    rig.watch.tick(at(diag_test::kAtSecondRefresh));
    expectReading(rig.flash, Outcome::Failed, "identity_changed");
}

// uses-cert: stamp GOLD B314-0840-634D-4D4A
TEST(U3WatchByHand, PadsThatCannotBeTakenReadFailedThenRecover)
{
    HandRig rig;
    rig.boot();
    rig.pins.claimResult =
        std::unexpected{platform::PlatformError::Driver};
    rig.watch.tick(at(diag_test::kAtRefresh));
    EXPECT_EQ(rig.flash.read().outcome, Outcome::Failed);
    rig.pins.claimResult = {};
    rig.answer(storage_test::kBoardU3);
    rig.watch.tick(at(diag_test::kAtSecondRefresh));
    EXPECT_EQ(rig.flash.read().outcome, Outcome::Passed);
}

// uses-cert: stamp GOLD E37C-EEB3-A0BB-6DEA
TEST(U3WatchByHand, AnAbsentPartSaysItsBytesAndDo)
{
    HandRig rig;
    rig.watch.booted(rig.reader.look(), at(diag_test::kFirstReadAt));
    expectReading(rig.flash, Outcome::Failed, "absent 00 00 00 do=0/1");
}

}  // namespace
