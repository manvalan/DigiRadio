// uses-cert: stamp-file GOLD 6AB9-AAEA-5E3B-EA41
/// @file
/// Host tests of the DAB events.

#include <gtest/gtest.h>

#include "dab_events_test_constants.hpp"
#include "dab_tuner_rig.hpp"
#include "radio/dab_events.hpp"

namespace {

using radio_test::DabRig;

/// Every known event of a reply reaches the log, the list not asked for.
// uses-cert: stamp GOLD B182-2B11-283F-3C6D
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
// uses-cert: stamp GOLD 6D68-7C98-4547-3136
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
