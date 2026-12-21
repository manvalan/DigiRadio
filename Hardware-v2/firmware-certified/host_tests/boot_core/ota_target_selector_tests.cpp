// uses-cert: stamp-file GOLD 6C58-65B7-621B-5C56
/// @file
/// Host tests of the choice of the OTA slot that receives a new image.

#include <cstddef>
#include <cstdint>
#include <expected>
#include <iterator>
#include <utility>

#include <gtest/gtest.h>

#include "boot/ota_target_selector.hpp"
#include "boot/slot_info.hpp"

namespace {

using boot::OtaTargetSelector;
using boot::RefusalReason;
using boot::RunningState;
using boot::SlotContent;
using boot::SlotInfo;
using Outcome = std::expected<std::uint8_t, RefusalReason>;
using SlotPair = std::pair<SlotInfo, SlotInfo>;

/// Index of the first OTA slot.
constexpr std::uint8_t kFirstSlot = 0;

/// Index of the second OTA slot.
constexpr std::uint8_t kSecondSlot = 1;

/// One row of the decision table: which slot runs, what each slot holds,
/// and the outcome the selector must give.
// uses-cert: stamp GOLD 3B43-249C-D99C-D5DD
struct Case {
    std::uint8_t runningIndex;
    SlotContent runningContent;
    SlotContent otherContent;
    Outcome expected;
};

/// Outcome of a refusal, in the form the table rows need.
// uses-cert: stamp GOLD 29A3-D356-6AD4-8AB8
constexpr Outcome refusedWith(RefusalReason reason)
{
    return std::unexpected(reason);
}

/// Every combination of the running slot content (3), the content of the
/// other slot (3) and the position of the running slot (2).
const Case kDecisionTable[] = {
    {kFirstSlot, SlotContent::Empty, SlotContent::Empty,
     refusedWith(RefusalReason::InvalidTable)},
    {kFirstSlot, SlotContent::Empty, SlotContent::Production,
     refusedWith(RefusalReason::InvalidTable)},
    {kFirstSlot, SlotContent::Empty, SlotContent::Safe,
     refusedWith(RefusalReason::InvalidTable)},
    {kFirstSlot, SlotContent::Production, SlotContent::Empty,
     refusedWith(RefusalReason::NoSafeSlotReachable)},
    {kFirstSlot, SlotContent::Production, SlotContent::Production,
     refusedWith(RefusalReason::NoSafeSlotReachable)},
    {kFirstSlot, SlotContent::Production, SlotContent::Safe,
     refusedWith(RefusalReason::NoWritableSlot)},
    {kFirstSlot, SlotContent::Safe, SlotContent::Empty, kSecondSlot},
    {kFirstSlot, SlotContent::Safe, SlotContent::Production, kSecondSlot},
    {kFirstSlot, SlotContent::Safe, SlotContent::Safe,
     refusedWith(RefusalReason::NoWritableSlot)},
    {kSecondSlot, SlotContent::Empty, SlotContent::Empty,
     refusedWith(RefusalReason::InvalidTable)},
    {kSecondSlot, SlotContent::Empty, SlotContent::Production,
     refusedWith(RefusalReason::InvalidTable)},
    {kSecondSlot, SlotContent::Empty, SlotContent::Safe,
     refusedWith(RefusalReason::InvalidTable)},
    {kSecondSlot, SlotContent::Production, SlotContent::Empty,
     refusedWith(RefusalReason::NoSafeSlotReachable)},
    {kSecondSlot, SlotContent::Production, SlotContent::Production,
     refusedWith(RefusalReason::NoSafeSlotReachable)},
    {kSecondSlot, SlotContent::Production, SlotContent::Safe,
     refusedWith(RefusalReason::NoWritableSlot)},
    {kSecondSlot, SlotContent::Safe, SlotContent::Empty, kFirstSlot},
    {kSecondSlot, SlotContent::Safe, SlotContent::Production, kFirstSlot},
    {kSecondSlot, SlotContent::Safe, SlotContent::Safe,
     refusedWith(RefusalReason::NoWritableSlot)},
};

/// Builds a slot description, failing the test if the index is invalid.
// uses-cert: stamp GOLD 086D-8CB3-B4D7-1F85
SlotInfo makeSlot(std::uint8_t index, SlotContent content, RunningState state)
{
    auto made = SlotInfo::create(index, content, state);
    EXPECT_TRUE(made.has_value());
    return made.value();
}

/// Index of the slot that is not the given one.
// uses-cert: stamp GOLD E4AF-5DDD-CF1A-1AB9
std::uint8_t otherIndexOf(std::uint8_t index)
{
    return index == kFirstSlot ? kSecondSlot : kFirstSlot;
}

/// The two slot descriptions of a table row, in slot order.
// uses-cert: stamp GOLD FFAD-DE7D-09AB-DC0C
SlotPair pairFor(const Case& row)
{
    const SlotInfo running = makeSlot(row.runningIndex, row.runningContent,
                                      RunningState::Running);
    const SlotInfo other = makeSlot(otherIndexOf(row.runningIndex),
                                    row.otherContent, RunningState::NotRunning);
    if (row.runningIndex == kFirstSlot) {
        return {running, other};
    }
    return {other, running};
}

}  // namespace

// uses-cert: stamp GOLD 6BD7-0AB3-DF1A-9EE2
TEST(OtaTargetSelector, DecisionTableCoversEveryCombination)
{
    for (std::size_t i = 0; i < std::size(kDecisionTable); ++i) {
        const SlotPair pair = pairFor(kDecisionTable[i]);
        EXPECT_EQ(OtaTargetSelector::select(pair.first, pair.second),
                  kDecisionTable[i].expected)
            << "row " << i;
    }
}

// uses-cert: stamp GOLD 7216-516F-2E71-5051
TEST(OtaTargetSelector, OutcomeDoesNotDependOnTheOrderOfTheSlots)
{
    for (std::size_t i = 0; i < std::size(kDecisionTable); ++i) {
        const SlotPair pair = pairFor(kDecisionTable[i]);
        EXPECT_EQ(OtaTargetSelector::select(pair.second, pair.first),
                  kDecisionTable[i].expected)
            << "row " << i;
    }
}

// uses-cert: stamp GOLD 4C61-A138-9F83-79BD
TEST(OtaTargetSelector, EqualIndicesAreAnInvalidTable)
{
    const SlotInfo first = makeSlot(kFirstSlot, SlotContent::Production,
                                    RunningState::Running);
    const SlotInfo second = makeSlot(kFirstSlot, SlotContent::Empty,
                                     RunningState::NotRunning);
    EXPECT_EQ(OtaTargetSelector::select(first, second),
              refusedWith(RefusalReason::InvalidTable));
}

// uses-cert: stamp GOLD B378-34AD-97EB-0813
TEST(OtaTargetSelector, TwoRunningSlotsAreAnInvalidTable)
{
    const SlotInfo first = makeSlot(kFirstSlot, SlotContent::Safe,
                                    RunningState::Running);
    const SlotInfo second = makeSlot(kSecondSlot, SlotContent::Safe,
                                     RunningState::Running);
    EXPECT_EQ(OtaTargetSelector::select(first, second),
              refusedWith(RefusalReason::InvalidTable));
}

// uses-cert: stamp GOLD DADB-5D1A-3312-D7C0
TEST(OtaTargetSelector, NoRunningSlotIsAnInvalidTable)
{
    const SlotInfo first = makeSlot(kFirstSlot, SlotContent::Safe,
                                    RunningState::NotRunning);
    const SlotInfo second = makeSlot(kSecondSlot, SlotContent::Empty,
                                     RunningState::NotRunning);
    EXPECT_EQ(OtaTargetSelector::select(first, second),
              refusedWith(RefusalReason::InvalidTable));
}
