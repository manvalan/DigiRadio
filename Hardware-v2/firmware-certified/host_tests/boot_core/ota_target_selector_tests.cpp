// uses-cert: stamp-file GOLD DFBF-6B35-2ED5-5FB2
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
using Outcome = std::expected<core::SlotIndex, RefusalReason>;
using SlotPair = std::pair<SlotInfo, SlotInfo>;

/// Index of the first OTA slot.
constexpr std::uint8_t kFirstSlot = 0;

/// Index of the second OTA slot.
constexpr std::uint8_t kSecondSlot = 1;

/// The first slot as the outcome of a choice.
constexpr auto kFirstTarget =
    core::SlotIndex::fixed(boot::SlotNumber{kFirstSlot});

/// The second slot as the outcome of a choice.
constexpr auto kSecondTarget =
    core::SlotIndex::fixed(boot::SlotNumber{kSecondSlot});

/// One row of the decision table: which slot runs, what each slot holds,
/// and the outcome the selector must give.
// uses-cert: stamp GOLD 72ED-3CB5-226F-E450
struct Case {
    std::uint8_t runningIndex;
    SlotContent runningContent;
    SlotContent otherContent;
    Outcome expected;
};

/// Outcome of a refusal, in the form the table rows need.
// uses-cert: stamp GOLD 606A-A0FB-E8C2-496C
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
    {kFirstSlot, SlotContent::Safe, SlotContent::Empty, kSecondTarget},
    {kFirstSlot, SlotContent::Safe, SlotContent::Production, kSecondTarget},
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
    {kSecondSlot, SlotContent::Safe, SlotContent::Empty, kFirstTarget},
    {kSecondSlot, SlotContent::Safe, SlotContent::Production, kFirstTarget},
    {kSecondSlot, SlotContent::Safe, SlotContent::Safe,
     refusedWith(RefusalReason::NoWritableSlot)},
};

/// Builds a slot description, failing the test if the index is invalid.
// uses-cert: stamp GOLD 074A-28AA-2C8A-312B
SlotInfo makeSlot(std::uint8_t index, SlotContent content, RunningState state)
{
    auto made = SlotInfo::create(boot::SlotNumber{index}, content, state);
    EXPECT_TRUE(made.has_value());
    return made.value();
}

/// Index of the slot that is not the given one.
// uses-cert: stamp GOLD F680-0EF7-96B8-917E
std::uint8_t otherIndexOf(std::uint8_t index)
{
    return index == kFirstSlot ? kSecondSlot : kFirstSlot;
}

/// The two slot descriptions of a table row, in slot order.
// uses-cert: stamp GOLD 8270-1D52-0720-9CFA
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

// uses-cert: stamp GOLD 88CA-A1DC-4594-B7C8
TEST(OtaTargetSelector, DecisionTableCoversEveryCombination)
{
    for (std::size_t i = 0; i < std::size(kDecisionTable); ++i) {
        const SlotPair pair = pairFor(kDecisionTable[i]);
        EXPECT_EQ(OtaTargetSelector::select(pair.first, pair.second),
                  kDecisionTable[i].expected)
            << "row " << i;
    }
}

// uses-cert: stamp GOLD CC32-E799-8095-DD48
TEST(OtaTargetSelector, OutcomeDoesNotDependOnTheOrderOfTheSlots)
{
    for (std::size_t i = 0; i < std::size(kDecisionTable); ++i) {
        const SlotPair pair = pairFor(kDecisionTable[i]);
        EXPECT_EQ(OtaTargetSelector::select(pair.second, pair.first),
                  kDecisionTable[i].expected)
            << "row " << i;
    }
}

// uses-cert: stamp GOLD 5672-A638-A9F4-519F
TEST(OtaTargetSelector, EqualIndicesAreAnInvalidTable)
{
    const SlotInfo first = makeSlot(kFirstSlot, SlotContent::Production,
                                    RunningState::Running);
    const SlotInfo second = makeSlot(kFirstSlot, SlotContent::Empty,
                                     RunningState::NotRunning);
    EXPECT_EQ(OtaTargetSelector::select(first, second),
              refusedWith(RefusalReason::InvalidTable));
}

// uses-cert: stamp GOLD 03CD-5853-15DC-437E
TEST(OtaTargetSelector, TwoRunningSlotsAreAnInvalidTable)
{
    const SlotInfo first = makeSlot(kFirstSlot, SlotContent::Safe,
                                    RunningState::Running);
    const SlotInfo second = makeSlot(kSecondSlot, SlotContent::Safe,
                                     RunningState::Running);
    EXPECT_EQ(OtaTargetSelector::select(first, second),
              refusedWith(RefusalReason::InvalidTable));
}

// uses-cert: stamp GOLD 794A-5EA7-8F64-0491
TEST(OtaTargetSelector, NoRunningSlotIsAnInvalidTable)
{
    const SlotInfo first = makeSlot(kFirstSlot, SlotContent::Safe,
                                    RunningState::NotRunning);
    const SlotInfo second = makeSlot(kSecondSlot, SlotContent::Empty,
                                     RunningState::NotRunning);
    EXPECT_EQ(OtaTargetSelector::select(first, second),
              refusedWith(RefusalReason::InvalidTable));
}
