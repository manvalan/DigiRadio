// uses-cert: stamp-file GOLD D88A-97F2-4A30-ECC8
/// @file
/// Host tests of the antenna capacitors in NVS.

#include <gtest/gtest.h>

#include <vector>

#include "../boot_shell/fake_esp_nvs_api.hpp"
#include "boot_shell/esp_values.hpp"
#include "radio_shell/antenna_store_constants.hpp"
#include "radio_shell_test_constants.hpp"
#include "radio_shell/nvs_antenna_store.hpp"

namespace {

/// Where the fake keeps the FM record.
constexpr char kStored[] = "dr_radio/ant_fm";

using radio_shell_test::kAntennaStep;
using radio_shell_test::kBadAntennaStep;

// uses-cert: stamp GOLD 96EB-4A69-FF1A-8A04
struct Rig {
    boot_shell_test::FakeEspNvsApi nvs;
    radio_shell::NvsAntennaCapStore store{nvs};
    radio::AntennaCapacitor chosen =
        radio::AntennaCapacitor::make(kAntennaStep).value();
};

// uses-cert: stamp GOLD 0FDF-4681-7B6A-535B
TEST(NvsAntennaCapStore, KeepsOneValueForEachBand)
{
    Rig rig;
    EXPECT_FALSE(rig.store.load(radio::Band::Fm));
    ASSERT_TRUE(rig.store.save(radio::Band::Fm, rig.chosen));
    EXPECT_EQ(rig.store.load(radio::Band::Fm)->chipValue(), kAntennaStep);
    EXPECT_FALSE(rig.store.load(radio::Band::Dab));
}

// uses-cert: stamp GOLD F7FA-84A3-79B4-818E
TEST(NvsAntennaCapStore, RefusesABadRecord)
{
    Rig rig;
    rig.nvs.state.blobs.values[kStored] = {
        radio_shell::kAntennaRecordVersion, kBadAntennaStep};
    EXPECT_FALSE(rig.store.load(radio::Band::Fm));
    rig.nvs.state.blobs.values[kStored] = {0, kAntennaStep};
    EXPECT_FALSE(rig.store.load(radio::Band::Fm));
    rig.nvs.state.blobs.values[kStored] = {1};
    EXPECT_FALSE(rig.store.load(radio::Band::Fm));
}

// uses-cert: stamp GOLD C89A-A927-0FBA-5C1C
TEST(NvsAntennaCapStore, ReportsAFailedWrite)
{
    Rig rig;
    rig.nvs.state.faults.commit = boot_shell::kEspFail;
    const auto saved = rig.store.save(radio::Band::Dab, rig.chosen);
    ASSERT_FALSE(saved);
    EXPECT_EQ(saved.error(), radio::AntennaStoreError::WriteFailed);
}

}  // namespace
