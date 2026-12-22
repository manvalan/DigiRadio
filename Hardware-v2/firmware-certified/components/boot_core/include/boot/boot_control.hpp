// uses-cert: stamp-file GOLD A48D-9F78-D182-D2F9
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
// uses-cert: stamp GOLD B8DA-D3DF-BE3D-5789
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
};

}  // namespace boot
