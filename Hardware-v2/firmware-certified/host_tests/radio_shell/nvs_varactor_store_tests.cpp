// uses-cert: stamp-file GOLD BC9E-005F-E4FF-D059
/// @file
/// Host tests of the DAB varactor line in NVS.

#include <gtest/gtest.h>

#include "../boot_shell/fake_esp_nvs_api.hpp"
#include "../radio_core/varactor_test_constants.hpp"
#include "boot_shell/esp_values.hpp"
#include "radio_shell/nvs_varactor_store.hpp"

namespace {

/// Where the fake keeps the record.
constexpr char kStored[] = "dr_radio/fe_dab";

/// The store over the fake NVS, and the line of board 1.
// uses-cert: stamp GOLD 5211-21B5-95B4-6B96
struct Rig {
    boot_shell_test::FakeEspNvsApi nvs;
    radio_shell::NvsVaractorStore store{nvs};
    radio::VaractorLine line = *radio::VaractorLine::make(
        {radio_test::kBoardSlope, radio_test::kBoardIntercept});
};

}  // namespace

/// Nothing written reads Absent; a save reads back as it was.
// uses-cert: stamp GOLD B2CF-3742-F2E3-044F
TEST(NvsVaractorStore, KeepsTheLineUnderItsKey)
{
    Rig rig;
    EXPECT_EQ(rig.store.read().state, radio::RecordState::Absent);
    ASSERT_TRUE(rig.store.save(rig.line));
    EXPECT_EQ(rig.nvs.state.blobs.values[kStored].size(),
              radio_test::kBoardRecord.size());
    const radio::VaractorRead read = rig.store.read();
    EXPECT_EQ(read.state, radio::RecordState::Valid);
    EXPECT_EQ(read.line, rig.line);
}

/// Spoilt bytes read Corrupt.
// uses-cert: stamp GOLD 6BCD-05ED-0068-4FD8
TEST(NvsVaractorStore, RefusesASpoiltRecord)
{
    Rig rig;
    rig.nvs.state.blobs.values[kStored] = {radio::kVaractorRecordVersion};
    EXPECT_EQ(rig.store.read().state, radio::RecordState::Corrupt);
}

/// The factory erase removes the record and only it.
// uses-cert: stamp GOLD DA19-3ABB-5D68-127A
TEST(NvsVaractorStore, EraseLeavesNoRecord)
{
    Rig rig;
    ASSERT_TRUE(rig.store.save(rig.line));
    ASSERT_TRUE(rig.store.erase());
    EXPECT_EQ(rig.store.read().state, radio::RecordState::Absent);
}

/// A write that is not durable is told.
// uses-cert: stamp GOLD AA47-2BE5-42A9-5DF6
TEST(NvsVaractorStore, ReportsAFailedWrite)
{
    Rig rig;
    rig.nvs.state.faults.commit = boot_shell::kEspFail;
    EXPECT_EQ(rig.store.save(rig.line).error(),
              radio::VaractorStoreError::SaveFailed);
    EXPECT_EQ(rig.store.erase().error(),
              radio::VaractorStoreError::EraseFailed);
}

/// A memory that cannot be opened reads Unreadable.
// uses-cert: stamp GOLD E518-906C-0363-3F77
TEST(NvsVaractorStore, TellsAnUnreadableMemory)
{
    Rig rig;
    rig.nvs.state.faults.open = boot_shell::kEspFail;
    EXPECT_EQ(rig.store.read().state, radio::RecordState::Unreadable);
}
