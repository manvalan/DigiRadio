// uses-cert: stamp-file GOLD 2980-EBD5-9264-5507
/// @file
/// Tests of the OTA sink. The sink must never write the safe slot or the
/// running slot, and it must check the target with describe() before it
/// starts a write.
#include <cstddef>
#include <cstdint>
#include <expected>
#include <vector>

#include <gtest/gtest.h>

#include "boot/byte_size.hpp"
#include "boot/boot_constants.hpp"
#include "boot/partition_constants.hpp"
#include "boot/slot_info.hpp"
#include "boot_shell/idf_ota_sink.hpp"
#include "fake_flash.hpp"
#include "scripted_slot_table.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::SinkError;
using boot::SlotContent;
using boot_shell_test::kOtherSlotIndex;
using boot_shell_test::kPayloadByte;
using boot_shell_test::kRunningSlotIndex;
using boot_shell_test::kTestBlockBytes;
using boot_shell_test::OtaFixture;

/// Block of payload bytes the tests send to the sink.
// uses-cert: stamp GOLD C14D-6C12-C3FF-68A4
std::vector<std::uint8_t> payloadBlock()
{
    return std::vector<std::uint8_t>(kTestBlockBytes, kPayloadByte);
}

/// Test fixture: a sink that checks its target with the real slot table.
// uses-cert: stamp GOLD 1A98-8952-A5AA-D40E
class SinkTest : public OtaFixture {
public:
    /// Sink over the real slot table, which reads the fake flash.
    boot_shell::IdfOtaSink sink_{ota_, table_};

    /// Starts an image in the other slot and reports the result.
    // uses-cert: stamp GOLD EEF6-BCDA-1C2E-0672
    [[nodiscard]] std::expected<void, SinkError> beginOther()
    {
        return sink_.begin(boot_shell_test::kOtherSlot,
                           boot_shell_test::kTestImageBytes);
    }

    /// Installs a production image in the running slot and a copy of the
    /// given image in the other slot.
    // uses-cert: stamp GOLD ECE3-B9C7-1962-DA15
    void installBoard(std::vector<std::uint8_t> other)
    {
        installSlot(kRunningSlotIndex, boot_shell_test::productionImage());
        installSlot(kOtherSlotIndex, std::move(other));
    }
};

// uses-cert: stamp GOLD 32AA-837C-383A-1991
TEST_F(SinkTest, ProductionSlotAcceptsAndStoresTheBytes)
{
    installBoard(boot_shell_test::productionImage());
    ASSERT_TRUE(beginOther().has_value());
    ASSERT_TRUE(sink_.write(payloadBlock()).has_value());
    ASSERT_TRUE(sink_.finish().has_value());

    const auto other = slotRef(kOtherSlotIndex);
    EXPECT_EQ(flash_.writtenTo(other), kTestBlockBytes);
    EXPECT_EQ(flash_.bytesOf(other).front(), kPayloadByte);
}

// uses-cert: stamp GOLD 0250-AA56-A8EF-2869
TEST_F(SinkTest, FinishNeverSelectsTheBootSlot)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    static_cast<void>(sink_.write(payloadBlock()));
    static_cast<void>(sink_.finish());
    EXPECT_EQ(ota_.state.calls.setBoots, 0);
}

// uses-cert: stamp GOLD DD48-0519-A316-8012
TEST_F(SinkTest, SafeSlotIsRefusedAndNothingIsWritten)
{
    installBoard(boot_shell_test::safeImage());
    const std::vector<std::uint8_t> before =
        flash_.bytesOf(slotRef(kOtherSlotIndex));
    EXPECT_FALSE(beginOther().has_value());
    EXPECT_EQ(ota_.state.calls.begins, 0);
    EXPECT_EQ(flash_.writtenTo(slotRef(kOtherSlotIndex)), 0U);
    EXPECT_EQ(flash_.bytesOf(slotRef(kOtherSlotIndex)), before);
}

// uses-cert: stamp GOLD 8B42-79D3-423F-004F
TEST_F(SinkTest, RunningSlotIsRefusedAndNothingIsWritten)
{
    installBoard(boot_shell_test::productionImage());
    const auto refused = sink_.begin(boot_shell_test::kRunningSlot,
                                     boot_shell_test::kTestImageBytes);
    EXPECT_FALSE(refused.has_value());
    EXPECT_EQ(ota_.state.calls.begins, 0);
    EXPECT_EQ(flash_.writtenTo(slotRef(kRunningSlotIndex)), 0U);
}

// uses-cert: stamp GOLD 2718-47F6-4588-2F21
TEST_F(SinkTest, DescribeDecidesEvenWhenTheFlashLooksProduction)
{
    installBoard(boot_shell_test::productionImage());
    boot_shell_test::ScriptedSlotTable scripted{kRunningSlotIndex};
    scripted.setContent(kOtherSlotIndex, SlotContent::Safe);
    boot_shell::IdfOtaSink guarded{ota_, scripted};

    EXPECT_FALSE(guarded.begin(boot_shell_test::kOtherSlot,
                               boot_shell_test::kTestImageBytes)
                     .has_value());
    EXPECT_EQ(ota_.state.calls.begins, 0);
}

// uses-cert: stamp GOLD 2F0A-8C6B-F11C-F2D4
TEST_F(SinkTest, UnreadableSlotIsRefused)
{
    installBoard(boot_shell_test::productionImage());
    boot_shell_test::ScriptedSlotTable scripted{kRunningSlotIndex};
    scripted.makeUnreadable(kOtherSlotIndex);
    boot_shell::IdfOtaSink guarded{ota_, scripted};

    EXPECT_FALSE(guarded.begin(boot_shell_test::kOtherSlot,
                               boot_shell_test::kTestImageBytes)
                     .has_value());
    EXPECT_EQ(ota_.state.calls.begins, 0);
}

// uses-cert: stamp GOLD CE67-D048-B10D-0E62
TEST_F(SinkTest, IndexOutOfRangeIsRefused)
{
    installBoard(boot_shell_test::productionImage());
    EXPECT_FALSE(sink_.begin(boot_shell_test::kMissingSlot,
                             boot_shell_test::kTestImageBytes)
                     .has_value());
    EXPECT_EQ(ota_.state.calls.begins, 0);
}

// uses-cert: stamp GOLD 6B56-3BBF-B339-66C0
TEST_F(SinkTest, EmptyAndOversizeImagesAreRefused)
{
    installBoard(boot_shell_test::productionImage());
    EXPECT_FALSE(sink_.begin(boot_shell_test::kOtherSlot,
                             boot::byteSize(0)).has_value());
    EXPECT_FALSE(sink_.begin(boot_shell_test::kOtherSlot,
                             boot::kOtaSlotCapacityBytes +
                                 boot::byteSize(1))
                     .has_value());
    EXPECT_EQ(ota_.state.calls.begins, 0);
}

// uses-cert: stamp GOLD EC97-47FB-A85E-7664
TEST_F(SinkTest, BeginFailureIsStorageFailed)
{
    installBoard(boot_shell_test::productionImage());
    ota_.state.writeFaults.begin = boot_shell_test::kEspErrFlashFailed;
    const auto started = beginOther();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), SinkError::StorageFailed);
}

// uses-cert: stamp GOLD E07F-2207-137D-DBC3
TEST_F(SinkTest, WriteBeforeBeginIsRejected)
{
    installBoard(boot_shell_test::productionImage());
    const auto written = sink_.write(payloadBlock());
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), SinkError::Rejected);
    EXPECT_EQ(flash_.writtenTo(slotRef(kOtherSlotIndex)), 0U);
}

// uses-cert: stamp GOLD 5C07-9E4F-97F8-0029
TEST_F(SinkTest, WriteFailureIsStorageFailed)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    ota_.state.writeFaults.write = boot_shell_test::kEspErrFlashFailed;
    const auto written = sink_.write(payloadBlock());
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), SinkError::StorageFailed);
}

// uses-cert: stamp GOLD E5E2-21F8-7BF4-98E6
TEST_F(SinkTest, FinishFailureIsStorageFailed)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    ota_.state.writeFaults.end = boot_shell_test::kEspErrFlashFailed;
    const auto finished = sink_.finish();
    ASSERT_FALSE(finished.has_value());
    EXPECT_EQ(finished.error(), SinkError::StorageFailed);
}

// uses-cert: stamp GOLD AB48-529F-4A15-3E9A
TEST_F(SinkTest, AbortAfterBeginAbortsOnce)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    sink_.abort();
    EXPECT_EQ(ota_.state.calls.aborts, 1);
}

// uses-cert: stamp GOLD 8097-CE7C-9E05-DD07
TEST_F(SinkTest, AbortWithoutBeginDoesNothing)
{
    installBoard(boot_shell_test::productionImage());
    sink_.abort();
    EXPECT_EQ(ota_.state.calls.aborts, 0);
}

// uses-cert: stamp GOLD DD75-F2BF-9BCC-5A86
TEST_F(SinkTest, AbortedImageCannotBeWrittenAnymore)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    sink_.abort();
    EXPECT_FALSE(sink_.write(payloadBlock()).has_value());
    EXPECT_EQ(flash_.writtenTo(slotRef(kOtherSlotIndex)), 0U);
}

// uses-cert: stamp GOLD 384B-0083-2656-7A50
TEST_F(SinkTest, SecondBeginWhileWritingIsRejected)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    EXPECT_FALSE(beginOther().has_value());
    EXPECT_EQ(ota_.state.calls.begins, 1);
}

}  // namespace
