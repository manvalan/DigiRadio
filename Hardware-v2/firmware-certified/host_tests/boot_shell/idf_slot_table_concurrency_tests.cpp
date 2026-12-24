// uses-cert: stamp-file GOLD 1D22-87CD-BEC9-D01F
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
// uses-cert: stamp GOLD C840-2272-9242-BF10
class ConcurrentSlotTableTest : public boot_shell_test::OtaFixture {
public:
    /// Installs the two images.
    // uses-cert: stamp GOLD 8528-38BD-9E60-1C75
    void SetUp() override
    {
        installSlot(kRunningSlotIndex, boot_shell_test::productionImage());
        installSlot(kOtherSlotIndex, boot_shell_test::safeImage());
    }

    /// Describes the slot again and again and counts the answers that are
    /// not the expected content.
    // uses-cert: stamp GOLD 1850-3E1C-2942-C248
    int wrongAnswers(std::uint8_t index, SlotContent expected)
    {
        int wrong = 0;
        for (int round = 0; round < boot_shell_test::kReaderRounds; ++round) {
            const auto slot = table_.describe(boot::SlotNumber{index});
            wrong += slot && slot->content() == expected ? 0 : 1;
        }
        return wrong;
    }
};

// uses-cert: stamp GOLD 7D16-80D4-61A2-AC18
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
// uses-cert: stamp GOLD EB67-8215-4211-A711
class SecondReader {
public:
    /// Reads through the table of the fixture, which must outlive it.
    // uses-cert: stamp GOLD 7F99-3572-2329-04B6
    explicit SecondReader(ConcurrentSlotTableTest& board) : board_(board)
    {
        board_.ota_.state.afterRead =
            [this](boot_shell::PartitionRef partition, std::size_t offset) {
                startAtMarker(partition, offset);
            };
    }

    /// True once the second reader has run and found the production slot.
    // uses-cert: stamp GOLD D536-4E63-7A2C-A771
    bool sawProduction()
    {
        if (!other_.valid()) {
            return false;
        }
        const auto slot = other_.get();
        return slot && slot->content() == SlotContent::Production;
    }

private:
    // uses-cert: stamp GOLD EF30-CBA0-A0D6-B0F5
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
            return board_.table_.describe(boot::SlotNumber{kRunningSlotIndex});
        });
        static_cast<void>(other_.wait_for(std::chrono::milliseconds(
            boot_shell_test::kInterleaveWaitMs)));
    }

    ConcurrentSlotTableTest& board_;
    std::future<std::expected<boot::SlotInfo, boot::SlotError>> other_;
};

// uses-cert: stamp GOLD C557-2999-0F30-7DDF
TEST_F(ConcurrentSlotTableTest, ReaderArrivingMidScanDoesNotHideTheMarker)
{
    SecondReader second(*this);
    const auto safe = table_.describe(boot::SlotNumber{kOtherSlotIndex});
    ASSERT_TRUE(safe.has_value());
    EXPECT_EQ(safe->content(), SlotContent::Safe);
    EXPECT_TRUE(second.sawProduction());
}

}  // namespace
