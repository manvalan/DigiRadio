// uses-cert: stamp-file GOLD C8E1-3A42-5767-A722
/// @file
/// Tests of the chip reset codes: each code maps to one raw cause, and the
/// boot core turns that cause into the kind the guard uses.
#include <array>
#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "boot/reset_reason.hpp"
#include "boot_shell/chip_reset_table.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/reset_cause.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::RawResetReason;
using boot::ResetKind;

constexpr std::size_t kCodeCount =
    static_cast<std::size_t>(boot_shell::kChipResetCodeCount);

/// Kind that the guard must see for each chip code, in code order.
constexpr std::array<ResetKind, kCodeCount> kExpectedKinds = {
    ResetKind::Other,      ResetKind::PowerOn,  ResetKind::External,
    ResetKind::Software,   ResetKind::Panic,    ResetKind::Watchdog,
    ResetKind::Watchdog,   ResetKind::Watchdog, ResetKind::DeepSleep,
    ResetKind::Brownout,   ResetKind::Other,
};

// uses-cert: stamp GOLD 155D-E488-70BF-D60C
TEST(ResetCause, EveryChipCodeMapsToItsKind)
{
    for (std::size_t code = 0; code < kCodeCount; ++code) {
        const auto chipCode = static_cast<boot_shell::EspCode>(code);
        const ResetKind kind =
            boot::mapResetReason(boot_shell::rawResetFromChip(chipCode));
        EXPECT_EQ(kind, kExpectedKinds[code]) << "chip code " << code;
    }
}

// uses-cert: stamp GOLD 94C9-28E0-A5A7-132F
TEST(ResetCause, CodeOutsideTheTableIsUnknown)
{
    EXPECT_EQ(boot_shell::rawResetFromChip(boot_shell_test::kUnknownChipCode),
              RawResetReason::Unknown);
}

// uses-cert: stamp GOLD 5885-5CEB-C74E-B355
TEST(ResetCause, NegativeCodeIsUnknown)
{
    EXPECT_EQ(boot_shell::rawResetFromChip(boot_shell_test::kNegativeChipCode),
              RawResetReason::Unknown);
}

// uses-cert: stamp GOLD 56E8-23D3-C9DB-22AA
TEST(ResetCause, TableHasOneEntryPerChipCode)
{
    EXPECT_EQ(boot_shell::kChipResetTable.size(), kCodeCount);
}

}  // namespace
