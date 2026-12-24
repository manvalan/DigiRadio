// uses-cert: stamp-file GOLD FCD9-91B8-6C68-98B5
/// @file
/// Translation of the chip's raw reset code into the boot core's cause.

#include "boot_shell/reset_cause.hpp"

#include <cstddef>

#include "boot_shell/chip_reset_table.hpp"
#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD E98C-69EA-DFFE-A5EA
boot::RawResetReason rawResetFromChip(EspCode code) noexcept
{
    if (code < 0 || code >= kChipResetCodeCount) {
        return boot::RawResetReason::Unknown;
    }
    return kChipResetTable[static_cast<std::size_t>(code)];
}

}  // namespace boot_shell
