// uses-cert: stamp-file GOLD CB89-A166-3EBC-9119
/// @file
/// Host tests of the settings of following in NVS.

#include <gtest/gtest.h>

#include <utility>

#include "../boot_shell/fake_esp_nvs_api.hpp"
#include "../radio_core/af_test_constants.hpp"
#include "boot_shell/esp_values.hpp"
#include "radio_shell/af_store_constants.hpp"
#include "radio_shell/nvs_af_settings_store.hpp"

namespace {

/// Where the fake keeps the record.
constexpr char kStored[] = "dr_radio/af";

// uses-cert: stamp GOLD B085-0538-99D1-CF37
struct Rig {
    boot_shell_test::FakeEspNvsApi nvs;
    radio_shell::NvsAfSettingsStore store{nvs};
};

// uses-cert: stamp GOLD 0ECF-D5A9-5D2E-94E2
radio::AfSettingsNow chosen()
{
    return {radio::AfFollow::Enabled,
            radio::DabReturnInterval::make(radio_test::kChosenMinutes)
                .value()};
}

// uses-cert: stamp GOLD CE3B-258A-873D-58E7
TEST(NvsAfSettingsStore, ReadsBackWhatItSaved)
{
    Rig rig;
    EXPECT_FALSE(rig.store.load());
    ASSERT_TRUE(rig.store.save(chosen()));
    EXPECT_EQ(rig.store.load(), chosen());
    EXPECT_EQ(rig.nvs.state.blobs.values.count(kStored), 1U);
}

// uses-cert: stamp GOLD D56B-7674-CC20-A494
TEST(NvsAfSettingsStore, RefusesABadRecordAndReportsAFailedWrite)
{
    Rig rig;
    rig.nvs.state.blobs.values[kStored] = {1};
    EXPECT_FALSE(rig.store.load());
    rig.nvs.state.blobs.values[kStored] = std::vector<std::uint8_t>(
        radio_shell::kAfRecordBytes, radio_shell::kAfRecordVersion +
                                         radio_shell::kAfRecordVersion);
    EXPECT_FALSE(rig.store.load());
    rig.nvs.state.faults.commit = boot_shell::kEspFail;
    const auto saved = rig.store.save(chosen());
    ASSERT_FALSE(saved);
    EXPECT_EQ(saved.error(), radio::AfStoreError::WriteFailed);
}

/// The record saved by the store, with one byte replaced.
// uses-cert: stamp GOLD BBE0-3ACE-E316-3E85
std::optional<radio::AfSettingsNow> loadWith(std::size_t at,
                                             std::uint8_t value)
{
    Rig rig;
    EXPECT_TRUE(rig.store.save(chosen()));
    rig.nvs.state.blobs.values[kStored].at(at) = value;
    return rig.store.load();
}

// uses-cert: stamp GOLD 2A3E-DBDE-5E96-6EDA
TEST(NvsAfSettingsStore, RefusesARecordOfAnotherVersion)
{
    EXPECT_FALSE(loadWith(radio_shell::kAfVersionAt,
                          radio_shell::kAfRecordVersion + 1));
}

// uses-cert: stamp GOLD EA99-FB9D-BA8C-0FBC
TEST(NvsAfSettingsStore, RefusesAFollowValueOutOfRange)
{
    EXPECT_FALSE(loadWith(
        radio_shell::kAfFollowAt,
        std::to_underlying(radio::AfFollow::Enabled) + 1));
}

}  // namespace
