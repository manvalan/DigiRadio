// uses-cert: stamp-file GOLD 5799-0D7E-D1B7-445F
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

// uses-cert: stamp GOLD 80F9-A00C-D1A7-2E64
IdfBootControl::IdfBootControl(IEspOtaApi& ota,
                               IEspDeferredRestart& restart) noexcept
    : ota_(ota), restart_(restart)
{
}

// uses-cert: stamp GOLD 694E-BC86-BA5F-4397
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

// uses-cert: stamp GOLD 6314-91CD-AAC2-A376
std::expected<void, boot::BootError> IdfBootControl::confirmRunning()
{
    if (!ota_.markRunningValid()) {
        return std::unexpected(boot::BootError::ConfirmFailed);
    }
    return {};
}

// uses-cert: stamp GOLD EC8B-A2C0-9EAE-A556
std::expected<void, boot::BootError> IdfBootControl::rejectRunning()
{
    if (!ota_.markRunningInvalidAndReboot()) {
        return std::unexpected(boot::BootError::RejectFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 7623-A399-D63A-48EF
void IdfBootControl::restart()
{
    restart_.restartAfter(boot::kRestartDelay);
}

// uses-cert: stamp GOLD 6DDB-8D73-F467-A3DE
boot::RestartState IdfBootControl::restartState() const noexcept
{
    return restart_.state();
}

}  // namespace boot_shell
