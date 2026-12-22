// uses-cert: stamp-file GOLD 5CEC-EB1F-661D-9B87
/// @file
/// Interface that chooses which image the board boots and confirms it.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/boot_error.hpp"
#include "boot/slot_info.hpp"

namespace boot {

/// Commands that decide the next boot and the fate of the running image.
/// The safe slot is never erased or written through this interface.
// uses-cert: stamp GOLD 37D3-8136-54F7-89F6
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

    /// Reboots the board after the answer to the caller has been sent.
    virtual void restart() = 0;
};

}  // namespace boot
