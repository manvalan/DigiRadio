// uses-cert: stamp-file GOLD BA55-B0A0-2CD8-EEC2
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

/// Whether the analog pins may be used, as far as the gate knows.
enum class PinGrant : std::uint8_t {
    /// The pins were floated; no one may drive them until a power-on.
    Withdrawn,
    /// The pins were not floated since the latest power-on command.
    Granted,
};

/// Whether an OTA forbids powering the domain on.
enum class OtaLock : std::uint8_t {
    /// Power-on commands are accepted.
    Open,
    /// Power-on commands are refused.
    Locked,
};

/// Whether an OTA took the domain off.
enum class OtaCut : std::uint8_t {
    /// No OTA found the domain on since it was last powered.
    None,
    /// An OTA found the domain on, and nothing powered it since.
    Cut,
};

/// The OTA lock, the grant on the pins and the count of power-ons. Only the
/// gate writes it; any task may read it meanwhile.
// uses-cert: stamp GOLD C0B2-3FFA-B303-055E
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
    /// Locked while an OTA forbids power-on.
    std::atomic<OtaLock> ota_{OtaLock::Open};
    /// Cut when an OTA found the domain on, until it is powered again.
    std::atomic<OtaCut> cut_{OtaCut::None};
    /// Off-to-on transitions since boot.
    std::atomic<std::uint32_t> powerCycles_{0};
    /// Withdrawn from the floating of the pins to the next power-on.
    std::atomic<PinGrant> grant_{PinGrant::Granted};
};

}  // namespace platform
