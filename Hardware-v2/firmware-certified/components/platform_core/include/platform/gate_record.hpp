// uses-cert: stamp-file GOLD 028C-1500-3354-3BC1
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
// uses-cert: stamp GOLD 90FA-01AD-3CD9-20A8
class GateRecord {
public:
    /// Refuses the use of the analog pins until a power-on.
    void withdrawPins() noexcept;

    /// True from withdrawPins until the next power-on.
    [[nodiscard]] bool pinsWithdrawn() const noexcept;

    /// Records a power-on command that succeeded: grants the pins again,
    /// forgets an OTA cut and, on a change from off to on, starts a new
    /// epoch that carries its cause, in one store.
    void notePoweredOn(PowerChange change, core::PoweredBy cause) noexcept;

    /// Locks for an OTA, remembering whether it found the domain on.
    void lockForOta(const PowerRails& rails) noexcept;

    /// Ends the lock of an OTA.
    void unlockAfterOta() noexcept;

    /// True from lockForOta until unlockAfterOta.
    [[nodiscard]] bool otaLocked() const noexcept;

    /// True while locked, or while an OTA that found the domain on has not
    /// been followed by a power-on.
    [[nodiscard]] bool heldOffByOta() const noexcept;

    /// The epoch of the latest change from off to on, with its cause.
    [[nodiscard]] core::PowerEpoch powerEpoch() const noexcept;

private:
    /// Locked while an OTA forbids power-on.
    std::atomic<OtaLock> ota_{OtaLock::Open};
    /// Cut when an OTA found the domain on, until it is powered again.
    std::atomic<OtaCut> cut_{OtaCut::None};
    /// Moves on at every off-to-on transition.
    std::atomic<core::PowerEpoch> powerEpoch_{core::PowerEpoch::first()};
    /// Withdrawn from the floating of the pins to the next power-on.
    std::atomic<PinGrant> grant_{PinGrant::Granted};
};

}  // namespace platform
