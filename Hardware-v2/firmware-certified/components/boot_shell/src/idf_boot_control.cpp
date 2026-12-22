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

// uses-cert: stamp GOLD 31FA-4519-0A05-5A09
IdfBootControl::IdfBootControl(IEspOtaApi& ota,
                               IEspRestartApi& restart) noexcept
    : ota_(ota), restart_(restart)
{
}

// uses-cert: stamp GOLD BDE4-3B94-E307-0638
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

// uses-cert: stamp GOLD 832D-1F55-EB3D-C941
std::expected<void, boot::BootError> IdfBootControl::confirmRunning()
{
    if (!ota_.markRunningValid()) {
        return std::unexpected(boot::BootError::ConfirmFailed);
    }
    return {};
}

// uses-cert: stamp GOLD D37C-3555-7A20-A036
std::expected<void, boot::BootError> IdfBootControl::rejectRunning()
{
    if (!ota_.markRunningInvalidAndReboot()) {
        return std::unexpected(boot::BootError::RejectFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 0FF8-A801-5CB7-CC0A
void IdfBootControl::restart()
{
    restart_.restartAfter(boot::kRestartDelay);
}

}  // namespace boot_shell
