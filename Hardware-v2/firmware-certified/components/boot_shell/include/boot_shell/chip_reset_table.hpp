// uses-cert: stamp-file GOLD F7EA-275F-9C01-2874
/// @file
/// Kind of each raw reset code the chip reports, indexed by the code.
#pragma once

#include <array>

#include "boot/reset_reason.hpp"
#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

/// Raw reset cause of each chip code, in the order of the codes: entry i is
/// the cause of code i, as ESP-IDF numbers it (0 UNKNOWN, 1 POWERON, 2 EXT,
/// 3 SW, 4 PANIC, 5 INT_WDT, 6 TASK_WDT, 7 WDT, 8 DEEPSLEEP, 9 BROWNOUT,
/// 10 SDIO). The SDIO reset is not one the guard knows, so it is Unknown.
constexpr std::array<boot::RawResetReason, kChipResetCodeCount>
    kChipResetTable = {
        boot::RawResetReason::Unknown,
        boot::RawResetReason::PowerOn,
        boot::RawResetReason::External,
        boot::RawResetReason::Software,
        boot::RawResetReason::Panic,
        boot::RawResetReason::InterruptWdt,
        boot::RawResetReason::TaskWdt,
        boot::RawResetReason::OtherWdt,
        boot::RawResetReason::DeepSleep,
        boot::RawResetReason::Brownout,
        boot::RawResetReason::Unknown,
};

}  // namespace boot_shell
