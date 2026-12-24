// uses-cert: stamp-file GOLD D74D-30C2-729C-999E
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
// uses-cert: stamp GOLD 67E7-FF1A-16AC-1931
class IdfBootControl final : public boot::IBootControl {
public:
    /// Works through the OTA and restart seams, which must outlive the
    /// control.
    IdfBootControl(IEspOtaApi& ota, IEspDeferredRestart& restart) noexcept;

    /// Makes the slot with the given index the one booted next.
    [[nodiscard]] std::expected<void, boot::BootError> selectSlot(
        boot::SlotNumber number) override;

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
