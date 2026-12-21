// uses-cert: stamp-file GOLD 0D70-056D-DC06-E36C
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

// uses-cert: stamp GOLD 4C47-BB9D-B87B-EB28
TEST(ResetCause, EveryChipCodeMapsToItsKind)
{
    for (std::size_t code = 0; code < kCodeCount; ++code) {
        const auto chipCode = static_cast<boot_shell::EspCode>(code);
        const ResetKind kind =
            boot::mapResetReason(boot_shell::rawResetFromChip(chipCode));
        EXPECT_EQ(kind, kExpectedKinds[code]) << "chip code " << code;
    }
}

// uses-cert: stamp GOLD EE30-7F4C-DC32-1918
TEST(ResetCause, CodeOutsideTheTableIsUnknown)
{
    EXPECT_EQ(boot_shell::rawResetFromChip(boot_shell_test::kUnknownChipCode),
              RawResetReason::Unknown);
}

// uses-cert: stamp GOLD 922A-A18D-DAA7-899B
TEST(ResetCause, NegativeCodeIsUnknown)
{
    EXPECT_EQ(boot_shell::rawResetFromChip(boot_shell_test::kNegativeChipCode),
              RawResetReason::Unknown);
}

// uses-cert: stamp GOLD 73E2-5B9B-A1F4-ADE7
TEST(ResetCause, TableHasOneEntryPerChipCode)
{
    EXPECT_EQ(boot_shell::kChipResetTable.size(), kCodeCount);
}

}  // namespace
