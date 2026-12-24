// uses-cert: stamp-file GOLD 4928-CC30-6BDA-A7EC
/// @file
/// Tests of the mapping between OTA slot indices and partition subtypes.
#include <gtest/gtest.h>

#include "boot/partition_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/ota_subtypes.hpp"
#include "shell_test_constants.hpp"

namespace {

// uses-cert: stamp GOLD 10FF-5A8C-A6C3-9823
TEST(OtaSubtypes, FirstSlotUsesTheFirstOtaSubtype)
{
    EXPECT_EQ(boot_shell::subtypeOfSlot(boot_shell_test::kRunningSlotIndex),
              boot_shell::kFirstOtaSubtype);
}

// uses-cert: stamp GOLD 913B-210D-FA83-24AC
TEST(OtaSubtypes, SubtypeAndSlotRoundTripForEverySlot)
{
    for (std::uint8_t index = 0; index < boot::kOtaSlotCount; ++index) {
        const std::uint8_t subtype = boot_shell::subtypeOfSlot(index);
        EXPECT_EQ(boot_shell::slotOfSubtype(subtype), index);
    }
}

// uses-cert: stamp GOLD 18CD-06A4-EDC0-7963
TEST(OtaSubtypes, SecondSlotIsTheSubtypeAfterTheFirst)
{
    EXPECT_EQ(boot_shell::subtypeOfSlot(boot_shell_test::kOtherSlotIndex),
              boot_shell::kFirstOtaSubtype + 1);
}

}  // namespace
