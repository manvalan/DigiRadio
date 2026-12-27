// uses-cert: stamp-file GOLD B89B-277E-948D-CD95
/// @file
/// Tests that the slot table never reads the running slot: this firmware is
/// never the safe image, so the slot it runs from holds production. Reading
/// its 4 MB at every question starved the BLE (Verifica 1, PR 312, N1).
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "boot/safe_slot.hpp"
#include "boot/slot_info.hpp"
#include "fake_flash.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::SlotContent;
using boot_shell_test::OtaFixture;
using boot_shell_test::productionImage;
using boot_shell_test::safeImage;

/// A fixture that counts the reads of the running slot.
// uses-cert: stamp GOLD B67A-DCEC-447D-773C
class RunningSlotTest : public OtaFixture {
protected:
    /// Installs the given images and starts counting.
    // uses-cert: stamp GOLD C06C-D52A-E77D-868A
    void install(std::vector<std::uint8_t> running,
                 std::vector<std::uint8_t> other)
    {
        const auto ref =
            installSlot(boot_shell_test::kRunningSlotIndex, std::move(running));
        installSlot(boot_shell_test::kOtherSlotIndex, std::move(other));
        ota_.state.afterRead = [this, ref](boot_shell::PartitionRef read,
                                           std::size_t /*offset*/) {
            runningReads_ += read == ref ? 1 : 0;
        };
    }

    /// Reads of the running slot so far.
    int runningReads_ = 0;
};

// uses-cert: stamp GOLD 3E4F-9DD4-F393-7D32
TEST_F(RunningSlotTest, TheRunningSlotIsProductionWithoutAnyRead)
{
    install(productionImage(), productionImage());
    const auto slot = table_.describe(boot_shell_test::kRunningSlot);
    ASSERT_TRUE(slot.has_value());
    EXPECT_EQ(slot->content(), SlotContent::Production);
    EXPECT_TRUE(slot->isRunning());
    EXPECT_EQ(runningReads_, 0);
}

// uses-cert: stamp GOLD 28A6-F965-AD9F-04A7
TEST_F(RunningSlotTest, LookingForTheSafeImageNeverReadsTheRunningSlot)
{
    install(productionImage(), productionImage());
    const auto safe = boot::findRestorableSafeSlot(table_);
    ASSERT_TRUE(safe.has_value());
    EXPECT_FALSE(safe->has_value());
    EXPECT_EQ(runningReads_, 0);
}

// uses-cert: stamp GOLD 282E-E288-F7E7-A9BD
TEST_F(RunningSlotTest, TheOtherSlotIsStillReadAndFound)
{
    install(productionImage(), safeImage());
    const auto safe = boot::findRestorableSafeSlot(table_);
    ASSERT_TRUE(safe.has_value());
    ASSERT_TRUE(safe->has_value());
    EXPECT_EQ(safe->value().value(), boot_shell_test::kOtherSlot);
    EXPECT_EQ(runningReads_, 0);
}

// uses-cert: stamp GOLD 4F3C-A8E2-AF80-9191
TEST_F(RunningSlotTest, AMarkerInTheRunningSlotDoesNotMakeItSafe)
{
    install(safeImage(), productionImage());
    const auto slot = table_.describe(boot_shell_test::kRunningSlot);
    ASSERT_TRUE(slot.has_value());
    EXPECT_EQ(slot->content(), SlotContent::Production);
}

// uses-cert: stamp GOLD 00A6-5F7C-6483-2761
TEST_F(RunningSlotTest, AReadFaultDoesNotTouchTheRunningSlot)
{
    install(productionImage(), productionImage());
    ota_.state.partitionFaults.read = boot_shell_test::kEspErrInvalidState;
    const auto running = table_.describe(boot_shell_test::kRunningSlot);
    const auto other = table_.describe(boot_shell_test::kOtherSlot);
    ASSERT_TRUE(running.has_value());
    EXPECT_EQ(running->content(), SlotContent::Production);
    EXPECT_FALSE(other.has_value());
}

}  // namespace
