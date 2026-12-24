// uses-cert: stamp-file GOLD 5CB0-5EC7-73F4-22D9
/// @file
/// Host tests of the DAB events.

#include <gtest/gtest.h>

#include "dab_events_test_constants.hpp"
#include "dab_tuner_rig.hpp"
#include "radio/dab_events.hpp"

namespace {

using radio_test::DabRig;

/// Every known event of a reply reaches the log, the list not asked for.
// uses-cert: stamp GOLD D4F1-A45C-6F3A-59DF
TEST(DabEvents, AllEventsAreKept)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventLinking);
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventOeAndFreq);
    EXPECT_TRUE(rig.tuner.refreshServiceList());
    EXPECT_TRUE(rig.tuner.refreshServiceList());
    const auto pending = rig.tuner.events().pending();
    EXPECT_EQ(pending.bits(), radio_test::kBothEventBits);
    EXPECT_TRUE(pending.hasLinkingNews());
    EXPECT_FALSE(pending.hasServiceList());
}

/// The reader takes them once; unknown bits are not events.
// uses-cert: stamp GOLD DC49-4E77-00D1-7F7A
TEST(DabEvents, ClearForgetsAndUnknownBitsAreNothing)
{
    radio::DabEventLog log;
    log.add(radio::DabEventFlags(radio_test::kLinkingBit));
    log.clear();
    EXPECT_EQ(log.pending(), radio::DabEventFlags{});
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventAllUnknown);
    EXPECT_TRUE(rig.tuner.refreshServiceList());
    EXPECT_FALSE(rig.tuner.events().pending().hasLinkingNews());
}

}  // namespace
