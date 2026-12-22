// uses-cert: stamp-file GOLD 7512-7EDB-71C0-956B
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
// uses-cert: stamp GOLD 4649-4D89-2B09-49CD
class IdfBootControl final : public boot::IBootControl {
public:
    /// Works through the OTA and restart seams, which must outlive the
    /// control.
    IdfBootControl(IEspOtaApi& ota, IEspRestartApi& restart) noexcept;

    /// Makes the slot with the given index the one booted next.
    [[nodiscard]] std::expected<void, boot::BootError> selectSlot(
        boot::SlotNumber number) override;

    /// Marks the running image as good, so that it is not rolled back.
    [[nodiscard]] std::expected<void, boot::BootError> confirmRunning()
        override;

    /// Marks the running image as bad and boots the other slot.
    [[nodiscard]] std::expected<void, boot::BootError> rejectRunning()
        override;

    /// Reboots the board after the answer to the caller has been sent.
    void restart() override;

private:
    IEspOtaApi& ota_;
    IEspRestartApi& restart_;
};

}  // namespace boot_shell
