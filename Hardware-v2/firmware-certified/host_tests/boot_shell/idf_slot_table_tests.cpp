// uses-cert: stamp-file GOLD 9BF9-2304-69A3-BA06
/// @file
/// Tests of the slot table: what each slot holds, what the flash reads show,
/// and that describing a slot never changes it.
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "boot/partition_constants.hpp"
#include "boot/safe_marker_constants.hpp"
#include "boot/slot_info.hpp"
#include "boot_shell/esp_constants.hpp"
#include "fake_flash.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::RunningState;
using boot::SlotContent;
using boot::SlotError;
using boot_shell_test::blankImage;
using boot_shell_test::imageWithMarkerAt;
using boot_shell_test::OtaFixture;
using boot_shell_test::productionImage;
using boot_shell_test::safeImage;

/// Content of the slot with the given index, after describing it.
// uses-cert: stamp GOLD 22B8-8F57-BE4A-4D20
SlotContent contentOf(boot_shell::IdfSlotTable& table, std::uint8_t index)
{
    const auto slot = table.describe(index);
    EXPECT_TRUE(slot.has_value());
    return slot->content();
}

/// Installs a production image in the running slot and the given image in
/// the other slot.
// uses-cert: stamp GOLD 3A08-005C-7C0A-2C9F
void installPair(OtaFixture& fixture, std::vector<std::uint8_t> other)
{
    fixture.installSlot(boot_shell_test::kRunningSlotIndex, productionImage());
    fixture.installSlot(boot_shell_test::kOtherSlotIndex, std::move(other));
}

using SlotTableTest = OtaFixture;

// uses-cert: stamp GOLD EB7A-306D-C621-7444
TEST_F(SlotTableTest, BlankSlotIsEmpty)
{
    installPair(*this, blankImage());
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Empty);
}

// uses-cert: stamp GOLD 3332-BFB2-1D84-FC4A
TEST_F(SlotTableTest, SlotWithoutPartitionIsEmpty)
{
    installSlot(boot_shell_test::kRunningSlotIndex, productionImage());
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Empty);
}

// uses-cert: stamp GOLD 3C05-9285-71C7-38FA
TEST_F(SlotTableTest, ImageWithoutMarkerIsProduction)
{
    installPair(*this, productionImage());
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Production);
}

// uses-cert: stamp GOLD 4A3A-4983-AD37-EC1F
TEST_F(SlotTableTest, MarkerInsideScannedPartMakesSafe)
{
    installPair(*this, safeImage());
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Safe);
}

// uses-cert: stamp GOLD A00A-0658-8C23-FD35
TEST_F(SlotTableTest, MarkerSplitAcrossTwoBlocksIsFound)
{
    const std::size_t split =
        boot::kScanChunkBytes - boot_shell_test::kMarkerSplitHeadBytes;
    installPair(*this, imageWithMarkerAt(split));
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Safe);
}

// uses-cert: stamp GOLD A271-0354-B6A3-A1B7
TEST_F(SlotTableTest, MarkerPastThreeMegabytesMakesSafe)
{
    installPair(*this,
                imageWithMarkerAt(boot_shell_test::kPastThreeMegabytesOffset));
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Safe);
}

// uses-cert: stamp GOLD CCC7-2284-145E-24FA
TEST_F(SlotTableTest, MarkerAtTheEndOfTheSlotMakesSafe)
{
    installPair(*this, imageWithMarkerAt(boot::kOtaSlotCapacityBytes
                                         - boot::kSafeMarkerLength));
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Safe);
}

// uses-cert: stamp GOLD D556-A81E-4D6B-F543
TEST_F(SlotTableTest, RejectsIndexOutOfRange)
{
    const auto slot = table_.describe(boot_shell_test::kOutOfRangeSlot);
    ASSERT_FALSE(slot.has_value());
    EXPECT_EQ(slot.error(), SlotError::IndexOutOfRange);
}

// uses-cert: stamp GOLD A397-AF05-C1EA-5C87
TEST_F(SlotTableTest, ReadFailureIsReadFailed)
{
    installPair(*this, safeImage());
    ota_.state.partitionFaults.read = boot_shell_test::kEspErrInvalidState;
    const auto slot = table_.describe(boot_shell_test::kOtherSlotIndex);
    ASSERT_FALSE(slot.has_value());
    EXPECT_EQ(slot.error(), SlotError::ReadFailed);
}

// uses-cert: stamp GOLD 15FF-3D0A-D8EA-933D
TEST_F(SlotTableTest, DescriptionFailureOtherThanNotFoundIsReadFailed)
{
    installPair(*this, productionImage());
    ota_.state.partitionFaults.describe =
        boot_shell_test::kEspErrInvalidState;
    const auto slot = table_.describe(boot_shell_test::kOtherSlotIndex);
    ASSERT_FALSE(slot.has_value());
    EXPECT_EQ(slot.error(), SlotError::ReadFailed);
}

// uses-cert: stamp GOLD 87A2-3548-F001-0B59
TEST_F(SlotTableTest, MarksTheRunningSlot)
{
    installPair(*this, productionImage());
    const auto running = table_.describe(boot_shell_test::kRunningSlotIndex);
    const auto other = table_.describe(boot_shell_test::kOtherSlotIndex);
    ASSERT_TRUE(running.has_value());
    ASSERT_TRUE(other.has_value());
    EXPECT_TRUE(running->isRunning());
    EXPECT_FALSE(other->isRunning());
}

// uses-cert: stamp GOLD 1863-4551-EB99-2B04
TEST_F(SlotTableTest, ReportsTheRunningIndex)
{
    EXPECT_EQ(table_.runningIndex(), boot_shell_test::kRunningSlotIndex);
}

// uses-cert: stamp GOLD 936C-B7DB-6FED-4CE7
TEST_F(SlotTableTest, DescribingNeverWritesAnySlot)
{
    installPair(*this, safeImage());
    static_cast<void>(table_.describe(boot_shell_test::kRunningSlotIndex));
    static_cast<void>(table_.describe(boot_shell_test::kOtherSlotIndex));
    EXPECT_EQ(flash_.writtenTo(slotRef(boot_shell_test::kRunningSlotIndex)),
              0);
    EXPECT_EQ(flash_.writtenTo(slotRef(boot_shell_test::kOtherSlotIndex)), 0U);
}

}  // namespace
