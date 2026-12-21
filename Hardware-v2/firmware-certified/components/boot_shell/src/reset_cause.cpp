// uses-cert: stamp-file GOLD 297F-9944-8585-1980
/// @file
/// Translation of the chip's raw reset code into the boot core's cause.

#include "boot_shell/reset_cause.hpp"

#include <cstddef>

#include "boot_shell/chip_reset_table.hpp"
#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 7E20-6F31-35F7-1910
boot::RawResetReason rawResetFromChip(EspCode code) noexcept
{
    if (code < 0 || code >= kChipResetCodeCount) {
        return boot::RawResetReason::Unknown;
    }
    return kChipResetTable[static_cast<std::size_t>(code)];
}

}  // namespace boot_shell
