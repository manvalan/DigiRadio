// uses-cert: stamp-file GOLD 22FD-DBFC-71E9-EBD7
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

// uses-cert: stamp GOLD 8C30-32C2-2A82-C35D
IdfBootControl::IdfBootControl(IEspOtaApi& ota,
                               IEspDeferredRestart& restart) noexcept
    : ota_(ota), restart_(restart)
{
}

// uses-cert: stamp GOLD 7E27-1C73-E585-8636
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

// uses-cert: stamp GOLD E226-80D8-06C2-7A59
std::expected<void, boot::BootError> IdfBootControl::confirmRunning()
{
    if (!ota_.markRunningValid()) {
        return std::unexpected(boot::BootError::ConfirmFailed);
    }
    return {};
}

// uses-cert: stamp GOLD E054-4CA5-9C9B-8759
std::expected<void, boot::BootError> IdfBootControl::rejectRunning()
{
    if (!ota_.markRunningInvalidAndReboot()) {
        return std::unexpected(boot::BootError::RejectFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 3849-9AB5-4A8D-DE6F
void IdfBootControl::restart()
{
    restart_.restartAfter(boot::kRestartDelay);
}

// uses-cert: stamp GOLD D55E-C463-72DA-338D
boot::RestartState IdfBootControl::restartState() const noexcept
{
    return restart_.state();
}

}  // namespace boot_shell
