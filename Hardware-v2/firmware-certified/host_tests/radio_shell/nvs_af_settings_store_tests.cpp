// uses-cert: stamp-file GOLD D7C7-A1B4-E409-9998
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

// uses-cert: stamp GOLD B535-2433-F70A-1A36
struct Rig {
    boot_shell_test::FakeEspNvsApi nvs;
    radio_shell::NvsAfSettingsStore store{nvs};
};

// uses-cert: stamp GOLD 8075-B60E-326C-42E4
radio::AfSettingsNow chosen()
{
    return {radio::AfFollow::Enabled,
            radio::DabReturnInterval::make(radio_test::kChosenMinutes)
                .value()};
}

// uses-cert: stamp GOLD 09C9-1273-AB13-0F57
TEST(NvsAfSettingsStore, ReadsBackWhatItSaved)
{
    Rig rig;
    EXPECT_FALSE(rig.store.load());
    ASSERT_TRUE(rig.store.save(chosen()));
    EXPECT_EQ(rig.store.load(), chosen());
    EXPECT_EQ(rig.nvs.state.blobs.values.count(kStored), 1U);
}

// uses-cert: stamp GOLD 03D9-DD21-459A-EECC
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
// uses-cert: stamp GOLD D3CC-F538-FC3B-C739
std::optional<radio::AfSettingsNow> loadWith(std::size_t at,
                                             std::uint8_t value)
{
    Rig rig;
    EXPECT_TRUE(rig.store.save(chosen()));
    rig.nvs.state.blobs.values[kStored].at(at) = value;
    return rig.store.load();
}

// uses-cert: stamp GOLD 752F-45D4-525B-416A
TEST(NvsAfSettingsStore, RefusesARecordOfAnotherVersion)
{
    EXPECT_FALSE(loadWith(radio_shell::kAfVersionAt,
                          radio_shell::kAfRecordVersion + 1));
}

// uses-cert: stamp GOLD 8E03-84E6-2548-14FD
TEST(NvsAfSettingsStore, RefusesAFollowValueOutOfRange)
{
    EXPECT_FALSE(loadWith(
        radio_shell::kAfFollowAt,
        std::to_underlying(radio::AfFollow::Enabled) + 1));
}

}  // namespace
