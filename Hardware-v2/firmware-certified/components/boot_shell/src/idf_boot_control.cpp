// uses-cert: stamp-file GOLD 2B37-43C2-033F-070D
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

// uses-cert: stamp GOLD 9108-60CC-4504-475B
IdfBootControl::IdfBootControl(IEspOtaApi& ota,
                               IEspRestartApi& restart) noexcept
    : ota_(ota), restart_(restart)
{
}

// uses-cert: stamp GOLD 08FE-2891-64B4-1AF4
std::expected<void, boot::BootError> IdfBootControl::selectSlot(
    boot::SlotNumber number)
{
    const std::uint8_t index = number.value();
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

// uses-cert: stamp GOLD B07B-6312-234E-FFFA
std::expected<void, boot::BootError> IdfBootControl::confirmRunning()
{
    if (!ota_.markRunningValid()) {
        return std::unexpected(boot::BootError::ConfirmFailed);
    }
    return {};
}

// uses-cert: stamp GOLD E6FD-9C58-EF1A-A6BF
std::expected<void, boot::BootError> IdfBootControl::rejectRunning()
{
    if (!ota_.markRunningInvalidAndReboot()) {
        return std::unexpected(boot::BootError::RejectFailed);
    }
    return {};
}

// uses-cert: stamp GOLD D9DA-E1B6-01E2-6F34
void IdfBootControl::restart()
{
    restart_.restartAfter(boot::kRestartDelay);
}

}  // namespace boot_shell
