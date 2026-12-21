// uses-cert: stamp-file GOLD B10E-9A42-72FE-DCA4
/// @file
/// What the analog gate remembers beside the state of the power switch.
#pragma once

#include <atomic>
#include <cstdint>

#include "core/power_epoch.hpp"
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

/// The OTA lock, the grant on the pins and the epoch of the power. Only the
/// gate writes it; any task may read it meanwhile.
// uses-cert: stamp GOLD A1B0-4707-1546-6A19
class GateRecord {
public:
    /// Refuses the use of the analog pins until a power-on.
    void withdrawPins() noexcept;

    /// True from withdrawPins until the next power-on.
    [[nodiscard]] bool pinsWithdrawn() const noexcept;

    /// Records a power-on command that succeeded: grants the pins again,
    /// forgets an OTA cut and starts a new epoch on a change from off to on.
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

    /// The epoch of the latest change from off to on.
    [[nodiscard]] core::PowerEpoch powerCycles() const noexcept;

private:
    /// Locked while an OTA forbids power-on.
    std::atomic<OtaLock> ota_{OtaLock::Open};
    /// Cut when an OTA found the domain on, until it is powered again.
    std::atomic<OtaCut> cut_{OtaCut::None};
    /// Moves on at every off-to-on transition.
    std::atomic<core::PowerEpoch> powerCycles_{core::PowerEpoch::first()};
    /// Withdrawn from the floating of the pins to the next power-on.
    std::atomic<PinGrant> grant_{PinGrant::Granted};
};

}  // namespace platform
