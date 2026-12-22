// uses-cert: stamp-file GOLD 3B70-C54D-E03A-1131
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
// uses-cert: stamp GOLD 1BA9-AEA5-546C-6A9A
std::vector<std::uint8_t> payloadBlock()
{
    return std::vector<std::uint8_t>(kTestBlockBytes, kPayloadByte);
}

/// Test fixture: a sink that checks its target with the real slot table.
// uses-cert: stamp GOLD 7C03-CC72-9E63-75A8
class SinkTest : public OtaFixture {
public:
    /// Sink over the real slot table, which reads the fake flash.
    boot_shell::IdfOtaSink sink_{ota_, table_};

    /// Starts an image in the other slot and reports the result.
    // uses-cert: stamp GOLD 1980-ABBE-9DDF-1630
    [[nodiscard]] std::expected<void, SinkError> beginOther()
    {
        return sink_.begin(boot_shell_test::kOtherSlot,
                           boot_shell_test::kTestImageBytes);
    }

    /// Installs a production image in the running slot and a copy of the
    /// given image in the other slot.
    // uses-cert: stamp GOLD F0F9-B949-060D-F780
    void installBoard(std::vector<std::uint8_t> other)
    {
        installSlot(kRunningSlotIndex, boot_shell_test::productionImage());
        installSlot(kOtherSlotIndex, std::move(other));
    }
};

// uses-cert: stamp GOLD E158-AED1-C6A6-283B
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

// uses-cert: stamp GOLD 5EC0-F69C-31BD-5052
TEST_F(SinkTest, FinishNeverSelectsTheBootSlot)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    static_cast<void>(sink_.write(payloadBlock()));
    static_cast<void>(sink_.finish());
    EXPECT_EQ(ota_.state.calls.setBoots, 0);
}

// uses-cert: stamp GOLD BF41-B2E3-2195-CC06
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

// uses-cert: stamp GOLD 84A3-5E49-878B-570A
TEST_F(SinkTest, RunningSlotIsRefusedAndNothingIsWritten)
{
    installBoard(boot_shell_test::productionImage());
    const auto refused = sink_.begin(boot_shell_test::kRunningSlot,
                                     boot_shell_test::kTestImageBytes);
    EXPECT_FALSE(refused.has_value());
    EXPECT_EQ(ota_.state.calls.begins, 0);
    EXPECT_EQ(flash_.writtenTo(slotRef(kRunningSlotIndex)), 0U);
}

// uses-cert: stamp GOLD 1BE1-8E6A-135E-B57C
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

// uses-cert: stamp GOLD B02B-D7C9-644D-34BE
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

// uses-cert: stamp GOLD CC1A-EE4E-BB2B-6251
TEST_F(SinkTest, IndexOutOfRangeIsRefused)
{
    installBoard(boot_shell_test::productionImage());
    EXPECT_FALSE(sink_.begin(boot_shell_test::kMissingSlot,
                             boot_shell_test::kTestImageBytes)
                     .has_value());
    EXPECT_EQ(ota_.state.calls.begins, 0);
}

// uses-cert: stamp GOLD 728B-2DAA-D67E-70C6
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

// uses-cert: stamp GOLD 1896-9132-12A9-BF90
TEST_F(SinkTest, BeginFailureIsStorageFailed)
{
    installBoard(boot_shell_test::productionImage());
    ota_.state.writeFaults.begin = boot_shell_test::kEspErrFlashFailed;
    const auto started = beginOther();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), SinkError::StorageFailed);
}

// uses-cert: stamp GOLD 669A-CD95-6567-E411
TEST_F(SinkTest, WriteBeforeBeginIsRejected)
{
    installBoard(boot_shell_test::productionImage());
    const auto written = sink_.write(payloadBlock());
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), SinkError::Rejected);
    EXPECT_EQ(flash_.writtenTo(slotRef(kOtherSlotIndex)), 0U);
}

// uses-cert: stamp GOLD A2E2-FAFD-5980-4A56
TEST_F(SinkTest, WriteFailureIsStorageFailed)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    ota_.state.writeFaults.write = boot_shell_test::kEspErrFlashFailed;
    const auto written = sink_.write(payloadBlock());
    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), SinkError::StorageFailed);
}

// uses-cert: stamp GOLD EDCD-514A-B358-74B3
TEST_F(SinkTest, FinishFailureIsStorageFailed)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    ota_.state.writeFaults.end = boot_shell_test::kEspErrFlashFailed;
    const auto finished = sink_.finish();
    ASSERT_FALSE(finished.has_value());
    EXPECT_EQ(finished.error(), SinkError::StorageFailed);
}

// uses-cert: stamp GOLD 1059-6607-EE45-ED53
TEST_F(SinkTest, AbortAfterBeginAbortsOnce)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    sink_.abort();
    EXPECT_EQ(ota_.state.calls.aborts, 1);
}

// uses-cert: stamp GOLD 7641-1C88-CD17-370F
TEST_F(SinkTest, AbortWithoutBeginDoesNothing)
{
    installBoard(boot_shell_test::productionImage());
    sink_.abort();
    EXPECT_EQ(ota_.state.calls.aborts, 0);
}

// uses-cert: stamp GOLD 81B8-DCC6-46E0-AD37
TEST_F(SinkTest, AbortedImageCannotBeWrittenAnymore)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    sink_.abort();
    EXPECT_FALSE(sink_.write(payloadBlock()).has_value());
    EXPECT_EQ(flash_.writtenTo(slotRef(kOtherSlotIndex)), 0U);
}

// uses-cert: stamp GOLD 7B11-3124-D31E-8D48
TEST_F(SinkTest, SecondBeginWhileWritingIsRejected)
{
    installBoard(boot_shell_test::productionImage());
    static_cast<void>(beginOther());
    EXPECT_FALSE(beginOther().has_value());
    EXPECT_EQ(ota_.state.calls.begins, 1);
}

}  // namespace
