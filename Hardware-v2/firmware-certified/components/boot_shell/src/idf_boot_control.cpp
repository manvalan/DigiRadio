// uses-cert: stamp-file GOLD D562-2B58-4C5A-A1D8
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

// uses-cert: stamp GOLD E82B-D1DC-4455-A6FB
IdfBootControl::IdfBootControl(IEspOtaApi& ota,
                               IEspDeferredRestart& restart) noexcept
    : ota_(ota), restart_(restart)
{
}

// uses-cert: stamp GOLD 5691-7019-033C-B6A0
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

// uses-cert: stamp GOLD 8A71-38DB-C4CE-B966
std::expected<void, boot::BootError> IdfBootControl::confirmRunning()
{
    if (!ota_.markRunningValid()) {
        return std::unexpected(boot::BootError::ConfirmFailed);
    }
    return {};
}

// uses-cert: stamp GOLD CAFF-5E77-6907-9860
std::expected<void, boot::BootError> IdfBootControl::rejectRunning()
{
    if (!ota_.markRunningInvalidAndReboot()) {
        return std::unexpected(boot::BootError::RejectFailed);
    }
    return {};
}

// uses-cert: stamp GOLD E4D0-FD8C-4834-ABA1
void IdfBootControl::restart()
{
    restart_.restartAfter(boot::kRestartDelay);
}

// uses-cert: stamp GOLD 147F-7189-F9D0-AC65
boot::RestartState IdfBootControl::restartState() const noexcept
{
    return restart_.state();
}

}  // namespace boot_shell
