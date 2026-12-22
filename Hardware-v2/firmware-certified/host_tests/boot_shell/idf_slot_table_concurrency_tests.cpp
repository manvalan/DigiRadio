// uses-cert: stamp-file GOLD E384-38A1-431F-533E
/// @file
/// Tests of the slot table with two readers at once: the safe slot is never
/// taken for a production slot, which would make it writable.
#include <chrono>
#include <cstddef>
#include <future>
#include <thread>

#include <gtest/gtest.h>

#include "boot/safe_marker_constants.hpp"
#include "boot/slot_info.hpp"
#include "fake_flash.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::SlotContent;
using boot_shell_test::kOtherSlotIndex;
using boot_shell_test::kRunningSlotIndex;

/// Fixture with a production image in the running slot and the safe image
/// in the other one.
// uses-cert: stamp GOLD D565-7014-3151-6C74
class ConcurrentSlotTableTest : public boot_shell_test::OtaFixture {
public:
    /// Installs the two images.
    // uses-cert: stamp GOLD BCA4-3231-9E12-FCA9
    void SetUp() override
    {
        installSlot(kRunningSlotIndex, boot_shell_test::productionImage());
        installSlot(kOtherSlotIndex, boot_shell_test::safeImage());
    }

    /// Describes the slot again and again and counts the answers that are
    /// not the expected content.
    // uses-cert: stamp GOLD 97B0-11C8-F68B-1812
    int wrongAnswers(std::uint8_t index, SlotContent expected)
    {
        int wrong = 0;
        for (int round = 0; round < boot_shell_test::kReaderRounds; ++round) {
            const auto slot = table_.describe(index);
            wrong += slot && slot->content() == expected ? 0 : 1;
        }
        return wrong;
    }
};

// uses-cert: stamp GOLD 259C-174E-6379-353A
TEST_F(ConcurrentSlotTableTest, TwoReadersInParallelAgreeOnEverySlot)
{
    int safeWrong = 0;
    int productionWrong = 0;
    {
        const std::jthread safeReader([this, &safeWrong] {
            safeWrong = wrongAnswers(kOtherSlotIndex, SlotContent::Safe);
        });
        const std::jthread productionReader([this, &productionWrong] {
            productionWrong =
                wrongAnswers(kRunningSlotIndex, SlotContent::Production);
        });
    }
    EXPECT_EQ(safeWrong, 0);
    EXPECT_EQ(productionWrong, 0);
}

/// Lets a second reader in right after the block that holds the marker has
/// been read and before the first reader has searched it.
// uses-cert: stamp GOLD AC23-24B3-9E50-BE22
class SecondReader {
public:
    /// Reads through the table of the fixture, which must outlive it.
    // uses-cert: stamp GOLD BA88-1C9E-9E8E-54BD
    explicit SecondReader(ConcurrentSlotTableTest& board) : board_(board)
    {
        board_.ota_.state.afterRead =
            [this](boot_shell::PartitionRef partition, std::size_t offset) {
                startAtMarker(partition, offset);
            };
    }

    /// True once the second reader has run and found the production slot.
    // uses-cert: stamp GOLD F4F3-E637-C25A-CA42
    bool sawProduction()
    {
        if (!other_.valid()) {
            return false;
        }
        const auto slot = other_.get();
        return slot && slot->content() == SlotContent::Production;
    }

private:
    // uses-cert: stamp GOLD 53B7-121A-C5E8-A4C8
    void startAtMarker(boot_shell::PartitionRef partition, std::size_t offset)
    {
        const bool holdsMarker =
            offset <= boot_shell_test::kMarkerMidOffset
            && boot_shell_test::kMarkerMidOffset
                   < offset + boot::kScanChunkBytes;
        if (partition != board_.slotRef(kOtherSlotIndex) || !holdsMarker) {
            return;
        }
        other_ = std::async(std::launch::async, [this] {
            return board_.table_.describe(kRunningSlotIndex);
        });
        static_cast<void>(other_.wait_for(std::chrono::milliseconds(
            boot_shell_test::kInterleaveWaitMs)));
    }

    ConcurrentSlotTableTest& board_;
    std::future<std::expected<boot::SlotInfo, boot::SlotError>> other_;
};

// uses-cert: stamp GOLD 3D6C-192F-7B4B-4D45
TEST_F(ConcurrentSlotTableTest, ReaderArrivingMidScanDoesNotHideTheMarker)
{
    SecondReader second(*this);
    const auto safe = table_.describe(kOtherSlotIndex);
    ASSERT_TRUE(safe.has_value());
    EXPECT_EQ(safe->content(), SlotContent::Safe);
    EXPECT_TRUE(second.sawProduction());
}

}  // namespace
