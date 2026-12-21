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

// uses-cert: stamp GOLD B3D4-4040-642A-B84F
IdfBootControl::IdfBootControl(IEspOtaApi& ota,
                               IEspRestartApi& restart) noexcept
    : ota_(ota), restart_(restart)
{
}

// uses-cert: stamp GOLD EDB9-572D-F3BA-5FC0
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

// uses-cert: stamp GOLD D224-EECA-6748-F30A
std::expected<void, boot::BootError> IdfBootControl::confirmRunning()
{
    if (!ota_.markRunningValid()) {
        return std::unexpected(boot::BootError::ConfirmFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 8877-9093-D957-A526
std::expected<void, boot::BootError> IdfBootControl::rejectRunning()
{
    if (!ota_.markRunningInvalidAndReboot()) {
        return std::unexpected(boot::BootError::RejectFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 8F8A-B753-C352-BA90
void IdfBootControl::restart()
{
    restart_.restartAfter(boot::kRestartDelayMs);
}

}  // namespace boot_shell
