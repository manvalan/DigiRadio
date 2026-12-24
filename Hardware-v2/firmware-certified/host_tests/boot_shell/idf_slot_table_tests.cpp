// uses-cert: stamp-file GOLD BA36-5123-CB74-DA21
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
// uses-cert: stamp GOLD 10A8-E20E-675D-9C2B
SlotContent contentOf(boot_shell::IdfSlotTable& table, std::uint8_t index)
{
    const auto slot = table.describe(boot::SlotNumber{index});
    EXPECT_TRUE(slot.has_value());
    return slot->content();
}

/// Installs a production image in the running slot and the given image in
/// the other slot.
// uses-cert: stamp GOLD 27D9-C82F-62C1-568F
void installPair(OtaFixture& fixture, std::vector<std::uint8_t> other)
{
    fixture.installSlot(boot_shell_test::kRunningSlotIndex, productionImage());
    fixture.installSlot(boot_shell_test::kOtherSlotIndex, std::move(other));
}

using SlotTableTest = OtaFixture;

// uses-cert: stamp GOLD 4C38-EF8D-D91F-60C1
TEST_F(SlotTableTest, BlankSlotIsEmpty)
{
    installPair(*this, blankImage());
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Empty);
}

// uses-cert: stamp GOLD 6913-8323-1E48-478D
TEST_F(SlotTableTest, SlotWithoutPartitionIsEmpty)
{
    installSlot(boot_shell_test::kRunningSlotIndex, productionImage());
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Empty);
}

// uses-cert: stamp GOLD 5ECC-1A47-F37C-AFEA
TEST_F(SlotTableTest, ImageWithoutMarkerIsProduction)
{
    installPair(*this, productionImage());
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Production);
}

// uses-cert: stamp GOLD 2425-A8D8-6735-60FF
TEST_F(SlotTableTest, MarkerInsideScannedPartMakesSafe)
{
    installPair(*this, safeImage());
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Safe);
}

// uses-cert: stamp GOLD 50F1-1617-41C4-2125
TEST_F(SlotTableTest, MarkerSplitAcrossTwoBlocksIsFound)
{
    const std::size_t split =
        boot::kScanChunkBytes - boot_shell_test::kMarkerSplitHeadBytes;
    installPair(*this, imageWithMarkerAt(split));
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Safe);
}

// uses-cert: stamp GOLD D920-6804-A44A-F614
TEST_F(SlotTableTest, MarkerPastThreeMegabytesMakesSafe)
{
    installPair(*this,
                imageWithMarkerAt(boot_shell_test::kPastThreeMegabytesOffset));
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Safe);
}

// uses-cert: stamp GOLD AEA3-1923-D41D-BF3A
TEST_F(SlotTableTest, MarkerAtTheEndOfTheSlotMakesSafe)
{
    installPair(*this, imageWithMarkerAt(boot::kScanLimitBytes
                                         - boot::kSafeMarkerLength));
    EXPECT_EQ(contentOf(table_, boot_shell_test::kOtherSlotIndex),
              SlotContent::Safe);
}

// uses-cert: stamp GOLD 01C2-D714-6BED-D6ED
TEST_F(SlotTableTest, RejectsIndexOutOfRange)
{
    const auto slot = table_.describe(boot_shell_test::kMissingSlot);
    ASSERT_FALSE(slot.has_value());
    EXPECT_EQ(slot.error(), SlotError::IndexOutOfRange);
}

// uses-cert: stamp GOLD 67B8-E18A-6F4A-42B7
TEST_F(SlotTableTest, ReadFailureIsReadFailed)
{
    installPair(*this, safeImage());
    ota_.state.partitionFaults.read = boot_shell_test::kEspErrInvalidState;
    const auto slot = table_.describe(boot_shell_test::kOtherSlot);
    ASSERT_FALSE(slot.has_value());
    EXPECT_EQ(slot.error(), SlotError::ReadFailed);
}

// uses-cert: stamp GOLD 39CC-C4AA-D1B6-A5A0
TEST_F(SlotTableTest, DescriptionFailureOtherThanNotFoundIsReadFailed)
{
    installPair(*this, productionImage());
    ota_.state.partitionFaults.describe =
        boot_shell_test::kEspErrInvalidState;
    const auto slot = table_.describe(boot_shell_test::kOtherSlot);
    ASSERT_FALSE(slot.has_value());
    EXPECT_EQ(slot.error(), SlotError::ReadFailed);
}

// uses-cert: stamp GOLD 7455-A29C-A819-871A
TEST_F(SlotTableTest, MarksTheRunningSlot)
{
    installPair(*this, productionImage());
    const auto running = table_.describe(boot_shell_test::kRunningSlot);
    const auto other = table_.describe(boot_shell_test::kOtherSlot);
    ASSERT_TRUE(running.has_value());
    ASSERT_TRUE(other.has_value());
    EXPECT_TRUE(running->isRunning());
    EXPECT_FALSE(other->isRunning());
}

// uses-cert: stamp GOLD 9D07-486C-41B6-6EA4
TEST_F(SlotTableTest, ReportsTheRunningIndex)
{
    EXPECT_EQ(table_.runningIndex(),
              boot_shell_test::kRunningSlot);
}

// uses-cert: stamp GOLD D28D-C520-4D11-F849
TEST_F(SlotTableTest, DescribingNeverWritesAnySlot)
{
    installPair(*this, safeImage());
    static_cast<void>(table_.describe(boot_shell_test::kRunningSlot));
    static_cast<void>(table_.describe(boot_shell_test::kOtherSlot));
    EXPECT_EQ(flash_.writtenTo(slotRef(boot_shell_test::kRunningSlotIndex)),
              0);
    EXPECT_EQ(flash_.writtenTo(slotRef(boot_shell_test::kOtherSlotIndex)), 0U);
}

}  // namespace
