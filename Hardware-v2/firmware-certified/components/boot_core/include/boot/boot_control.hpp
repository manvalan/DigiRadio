// uses-cert: stamp-file GOLD B8BC-4A9D-5E3D-7F11
/// @file
/// Interface that chooses which image the board boots and confirms it.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/boot_error.hpp"
#include "boot/restart_state.hpp"
#include "boot/slot_info.hpp"

namespace boot {

/// Commands that decide the next boot and the fate of the running image.
/// The safe slot is never erased or written through this interface.
// uses-cert: stamp GOLD 37EA-6F66-4265-F34E
class IBootControl {
public:
    /// Lets the concrete control release its resources.
    virtual ~IBootControl() = default;

    /// Makes the slot with the given number the one booted next.
    [[nodiscard]] virtual std::expected<void, BootError> selectSlot(
        SlotNumber number) = 0;

    /// Marks the running image as good, so that it is not rolled back.
    [[nodiscard]] virtual std::expected<void, BootError>
    confirmRunning() = 0;

    /// Marks the running image as bad and boots the other slot.
    [[nodiscard]] virtual std::expected<void, BootError> rejectRunning() = 0;

    /// Asks for a reboot and returns at once: the board reboots a short while
    /// later, so that the answer to the caller can be sent first.
    virtual void restart() = 0;

    /// What has been done about a restart so far. Any state but Idle means
    /// that the board is about to reboot: nothing new may start.
    [[nodiscard]] virtual RestartState restartState() const noexcept = 0;
};

}  // namespace boot
