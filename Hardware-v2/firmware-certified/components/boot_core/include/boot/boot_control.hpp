// uses-cert: stamp-file GOLD B981-7C8D-021A-6C2E
/// @file
/// Interface that chooses which image the board boots and confirms it.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/boot_error.hpp"

namespace boot {

/// Commands that decide the next boot and the fate of the running image.
/// The safe slot is never erased or written through this interface.
// uses-cert: stamp GOLD 2B27-DD88-E7A0-4BBC
class IBootControl {
public:
    /// Lets the concrete control release its resources.
    virtual ~IBootControl() = default;

    /// Makes the slot with the given index the one booted next.
    [[nodiscard]] virtual std::expected<void, BootError> selectSlot(
        std::uint8_t index) = 0;

    /// Marks the running image as good, so that it is not rolled back.
    [[nodiscard]] virtual std::expected<void, BootError>
    confirmRunning() = 0;

    /// Marks the running image as bad and boots the other slot.
    [[nodiscard]] virtual std::expected<void, BootError> rejectRunning() = 0;

    /// Reboots the board after the answer to the caller has been sent.
    virtual void restart() = 0;
};

}  // namespace boot
