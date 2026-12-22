// uses-cert: stamp-file GOLD 3944-8807-1179-181B
/// @file
/// Selection and confirmation of the booted image, through the OTA seam.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/boot_control.hpp"
#include "boot_shell/esp_ota_api.hpp"
#include "boot_shell/esp_restart_api.hpp"

namespace boot_shell {

/// Decides nothing: it forwards the commands of the boot core to the OTA
/// seam. Only confirmRunning() marks the running image valid.
// uses-cert: stamp GOLD 6C80-1E3A-A5B7-CEA2
class IdfBootControl final : public boot::IBootControl {
public:
    /// Works through the OTA and restart seams, which must outlive the
    /// control.
    IdfBootControl(IEspOtaApi& ota, IEspDeferredRestart& restart) noexcept;

    /// Makes the slot with the given index the one booted next.
    [[nodiscard]] std::expected<void, boot::BootError> selectSlot(
        std::uint8_t index) override;

    /// Marks the running image as good, so that it is not rolled back.
    [[nodiscard]] std::expected<void, boot::BootError> confirmRunning()
        override;

    /// Marks the running image as bad and boots the other slot.
    [[nodiscard]] std::expected<void, boot::BootError> rejectRunning()
        override;

    /// Asks the restart seam for a reboot after the approved delay.
    void restart() override;

    /// What the restart seam has done about a restart.
    [[nodiscard]] boot::RestartState restartState() const noexcept override;

private:
    IEspOtaApi& ota_;
    IEspDeferredRestart& restart_;
};

}  // namespace boot_shell
