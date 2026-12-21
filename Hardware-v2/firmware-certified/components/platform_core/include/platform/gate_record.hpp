// uses-cert: stamp-file GOLD 0105-60C5-68BE-9DBD
/// @file
/// What the analog gate remembers beside the state of the power switch.
#pragma once

#include <atomic>
#include <cstdint>

#include "platform/power_rails.hpp"

namespace platform {

/// Effect of a power-on command that succeeded.
enum class PowerChange : std::uint8_t {
    /// The domain was already on.
    Unchanged,
    /// The command took the domain from off to on.
    PoweredOn,
};

/// The OTA lock, the grant on the pins and the count of power-ons. Only the
/// gate writes it; any task may read it meanwhile.
// uses-cert: stamp GOLD 9DA1-0C49-928E-C49E
class GateRecord {
public:
    /// Refuses the use of the analog pins until a power-on.
    void withdrawPins() noexcept;

    /// True from withdrawPins until the next power-on.
    [[nodiscard]] bool pinsWithdrawn() const noexcept;

    /// Records a power-on command that succeeded: grants the pins again,
    /// forgets an OTA cut and counts a change from off to on.
    void notePoweredOn(PowerChange change) noexcept;

    /// Locks for an OTA, remembering whether it found the domain on.
    void lockForOta(const PowerRails& rails) noexcept;

    /// Ends the lock of an OTA.
    void unlockAfterOta() noexcept;

    /// True from lockForOta until unlockAfterOta.
    [[nodiscard]] bool otaLocked() const noexcept;

    /// True while locked, or while an OTA that found the domain on has not
    /// been followed by a power-on.
    [[nodiscard]] bool heldOffByOta() const noexcept;

    /// Times the domain went from off to on. It may wrap.
    [[nodiscard]] std::uint32_t powerCycles() const noexcept;

private:
    /// True while an OTA forbids power-on.
    std::atomic<bool> otaLocked_{false};
    /// True when an OTA found the domain on, until it is powered again.
    std::atomic<bool> cutByOta_{false};
    /// Off-to-on transitions since boot.
    std::atomic<std::uint32_t> powerCycles_{0};
    /// True from the floating of the pins until the next power-on command.
    std::atomic<bool> pinsWithdrawn_{false};
};

}  // namespace platform
