// uses-cert: stamp-file GOLD 9512-331E-F54B-6936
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
// uses-cert: stamp GOLD CDBA-A841-4C87-43DB
struct HandRig {
    storage_test::FakeU3BitBang pins;
    storage::U3BitBangReader reader{pins};
    diag::FlashU3Check flash;
    diag::U3Watch watch{flash, reader};

    /// Makes U3 answer this ID, idle.
    // uses-cert: stamp GOLD 1E12-30D3-B14F-A322
    void answer(const storage::JedecId& id)
    {
        pins.replies = {storage_test::kIdleStatus, id.manufacturer, id.type,
                        id.capacity};
    }

    /// The boot on a good part.
    // uses-cert: stamp GOLD 244B-A126-A524-9DA3
    void boot()
    {
        answer(storage_test::kBoardU3);
        watch.booted(reader.look(), at(diag_test::kFirstReadAt));
        pins.events.clear();
    }
};

// uses-cert: stamp GOLD 4D4B-12BE-6DA9-5467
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

// uses-cert: stamp GOLD 3CB1-177B-3CB2-B6D9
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

// uses-cert: stamp GOLD 7BF2-3760-E129-4D2E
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

// uses-cert: stamp GOLD 919D-C7C1-0539-7D6B
TEST(U3WatchByHand, AnAbsentPartSaysItsBytesAndDo)
{
    HandRig rig;
    rig.watch.booted(rig.reader.look(), at(diag_test::kFirstReadAt));
    expectReading(rig.flash, Outcome::Failed, "absent 00 00 00 do=0/1");
}

}  // namespace
