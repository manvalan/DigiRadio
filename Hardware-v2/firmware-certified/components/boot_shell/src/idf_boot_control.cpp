// uses-cert: stamp-file GOLD 139A-6CE8-0480-2906
/// @file
/// Selection and confirmation of the booted image, through the OTA seam.

#include "boot_shell/idf_boot_control.hpp"

#include <cstdint>
#include <expected>

#include "boot/boot_constants.hpp"
#include "boot/partition_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/ota_subtypes.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 551B-0B71-A840-1B7A
IdfBootControl::IdfBootControl(IEspOtaApi& ota,
                               IEspRestartApi& restart) noexcept
    : ota_(ota), restart_(restart)
{
}

// uses-cert: stamp GOLD D667-B975-1E8E-EE10
std::expected<void, boot::BootError> IdfBootControl::selectSlot(
    std::uint8_t index)
{
    if (index >= boot::kOtaSlotCount) {
        return std::unexpected(boot::BootError::InvalidSlot);
    }
    const PartitionRef partition =
        ota_.findOtaPartition(subtypeOfSlot(index));
    if (partition == kNoPartitionRef) {
        return std::unexpected(boot::BootError::InvalidSlot);
    }
    if (!ota_.setBootPartition(partition)) {
        return std::unexpected(boot::BootError::ActivationFailed);
    }
    return {};
}

// uses-cert: stamp GOLD D30B-253D-3CB2-7382
std::expected<void, boot::BootError> IdfBootControl::confirmRunning()
{
    if (!ota_.markRunningValid()) {
        return std::unexpected(boot::BootError::ConfirmFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 4FE0-F792-169F-A813
std::expected<void, boot::BootError> IdfBootControl::rejectRunning()
{
    if (!ota_.markRunningInvalidAndReboot()) {
        return std::unexpected(boot::BootError::RejectFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 6E1C-DB1B-7767-21E1
void IdfBootControl::restart()
{
    restart_.restartAfter(boot::kRestartDelayMs);
}

}  // namespace boot_shell
