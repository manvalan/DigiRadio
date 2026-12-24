// uses-cert: stamp-file GOLD FC3B-89AA-6337-B636
/// @file
/// Shared fixture of the OTA tests: a fake flash, the OTA seam over it and
/// the slot table that reads the slots through that seam.
#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "boot_shell/idf_slot_table.hpp"
#include "boot_shell/esp_constants.hpp"
#include "fake_esp_ota_api.hpp"
#include "fake_flash.hpp"
#include "shell_test_constants.hpp"

namespace boot_shell_test {

/// Subtype of the OTA slot with the given index, as the flash names it.
// uses-cert: stamp GOLD 71B5-3409-14BF-0A7C
inline std::uint8_t subtypeOfIndex(std::uint8_t index)
{
    return static_cast<std::uint8_t>(boot_shell::kFirstOtaSubtype + index);
}

/// Test fixture: every case starts from a board with no partitions, the
/// running firmware on the running slot.
// uses-cert: stamp GOLD DB45-49AC-9FAE-D92A
class OtaFixture : public ::testing::Test {
public:
    /// Puts the content into the OTA slot with the given index.
    // uses-cert: stamp GOLD D8AD-117C-A0F4-CADA
    boot_shell::PartitionRef installSlot(std::uint8_t index,
                                         std::vector<std::uint8_t> content)
    {
        return flash_.addPartition(subtypeOfIndex(index), std::move(content));
    }

    /// Reference of the partition of the OTA slot with the given index.
    // uses-cert: stamp GOLD 2D70-7D85-3236-2639
    [[nodiscard]] boot_shell::PartitionRef slotRef(std::uint8_t index) const
    {
        return flash_.find(subtypeOfIndex(index));
    }

    /// Flash of the board, with the bytes each slot holds.
    FakeFlash flash_;

    /// OTA seam over the flash; its faults and calls are set by the tests.
    FakeEspOtaApi ota_{flash_, subtypeOfIndex(kRunningSlotIndex)};

    /// Slot table that reads the slots through the OTA seam.
    boot_shell::IdfSlotTable table_{ota_};
};

}  // namespace boot_shell_test
