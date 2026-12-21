// uses-cert: stamp-file GOLD E6C4-7656-F5A5-0317
/// @file
/// Tests of the mapping between OTA slot indices and partition subtypes.
#include <gtest/gtest.h>

#include "boot/partition_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/ota_subtypes.hpp"
#include "shell_test_constants.hpp"

namespace {

// uses-cert: stamp GOLD 5C90-621A-EF49-944C
TEST(OtaSubtypes, FirstSlotUsesTheFirstOtaSubtype)
{
    EXPECT_EQ(boot_shell::subtypeOfSlot(boot_shell_test::kRunningSlotIndex),
              boot_shell::kFirstOtaSubtype);
}

// uses-cert: stamp GOLD A8B7-9D28-A63F-3648
TEST(OtaSubtypes, SubtypeAndSlotRoundTripForEverySlot)
{
    for (std::uint8_t index = 0; index < boot::kOtaSlotCount; ++index) {
        const std::uint8_t subtype = boot_shell::subtypeOfSlot(index);
        EXPECT_EQ(boot_shell::slotOfSubtype(subtype), index);
    }
}

// uses-cert: stamp GOLD BB92-CFAA-EEAB-748D
TEST(OtaSubtypes, SecondSlotIsTheSubtypeAfterTheFirst)
{
    EXPECT_EQ(boot_shell::subtypeOfSlot(boot_shell_test::kOtherSlotIndex),
              boot_shell::kFirstOtaSubtype + 1);
}

}  // namespace
