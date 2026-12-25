// uses-cert: stamp-file GOLD 29AD-9C9B-51D2-EBC7
/// @file
/// The boot control that holds the sound before the board can restart.
#pragma once

#include <expected>

#include "boot/boot_control.hpp"
#include "svc/sound_hold_port.hpp"

namespace composition {

/// Forwards to the boot control of the board; before a restart or a
/// rejection it holds the sound, for good: a restart is one way, and a
/// rejection that fails is followed by the one restart or leaves the board
/// muted.
// uses-cert: stamp GOLD 6764-1001-6F11-01A2
class SoundHoldingBootControl final : public boot::IBootControl {
public:
    /// The control and the hold must outlive this.
    SoundHoldingBootControl(boot::IBootControl& inner,
                            svc::ISoundHold& restartHold) noexcept;

    /// Forwarded.
    [[nodiscard]] std::expected<void, boot::BootError> selectSlot(
        boot::SlotNumber number) override;

    /// Forwarded.
    [[nodiscard]] std::expected<void, boot::BootError>
    confirmRunning() override;

    /// Holds the sound, then rejects the running image.
    [[nodiscard]] std::expected<void, boot::BootError>
    rejectRunning() override;

    /// Holds the sound, then asks for the reboot.
    void restart() override;

    /// Forwarded.
    [[nodiscard]] boot::RestartState restartState() const noexcept override;

private:
    boot::IBootControl& inner_;
    svc::ISoundHold& restartHold_;
};

}  // namespace composition
