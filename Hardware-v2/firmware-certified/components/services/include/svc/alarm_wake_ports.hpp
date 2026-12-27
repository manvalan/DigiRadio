// uses-cert: stamp-file GOLD CDE5-9EAB-0BC2-5406
/// @file
/// Ports the wake sequence of an alarm needs beyond the shared ones. The
/// steps cited are those of the approved sequence of the alarm that starts
/// from standby. The shared ports used as they are: IResumeRamp (step 4),
/// IVolume (step 5), ISourceSelect and ITuneTarget (step 7, the beep being
/// the source Beep), IStandby and IChosenVolume (closing).
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "core/point.hpp"
#include "core/unit_ranges.hpp"
#include "svc/station.hpp"

namespace svc {

/// Where the analog supply stands.
enum class WakeSupplyState : std::uint8_t { Off, Settling, On };

/// Why the policy does not let an alarm power the radio on (step 1).
enum class WakeSupplyRefusal : std::uint8_t {
    /// An update is in progress.
    Updating,
    /// Start-up delay, charge, boot-loop guard or battery.
    Forbidden,
};

/// Why the supply could not be switched.
enum class WakeSupplyError : std::uint8_t { Failed };

/// Steps 1 and 2: the analog supply as an alarm drives it, with the token
/// of the alarm. Who switches it on switches it off: release() gives back
/// only that power-on, unless a person has taken the radio: handOver().
// uses-cert: stamp GOLD FD21-DFDF-56FC-E403
class IWakeSupply {
public:
    /// Lets the concrete supply release its resources.
    virtual ~IWakeSupply() = default;

    /// Where the supply stands.
    [[nodiscard]] virtual WakeSupplyState state() const = 0;

    /// Whether an alarm may power the radio on now. Changes nothing.
    [[nodiscard]] virtual std::expected<void, WakeSupplyRefusal> mayPowerOn(
        core::Instant<core::ms> now) const = 0;

    /// Switches the supply on with the token of the alarm.
    [[nodiscard]] virtual std::expected<void, WakeSupplyError> powerOn(
        core::Instant<core::ms> now) = 0;

    /// Gives back the power-on of the alarm: the supply is as before it.
    [[nodiscard]] virtual std::expected<void, WakeSupplyError> release() = 0;

    /// Forgets the power-on of the alarm and does not touch the supply: from
    /// here on the rules of the person apply.
    virtual void handOver() noexcept = 0;
};

/// The reasons that hold the sound, as the sound gate of the DSP has them.
enum class WakeHold : std::uint8_t {
    Stopping,
    SleepFade,
    DspDownload,
    Ota,
    Restart,
    Standby,
};

/// What the DSP task last published, and what holds the sound (steps 3, 5
/// and 7). Changes nothing.
// uses-cert: stamp GOLD 155F-8E92-B9BD-3CAF
class IWakeSound {
public:
    /// Lets the concrete view release its resources.
    virtual ~IWakeSound() = default;

    /// Step 3: the program is Running and the audio of the chip was read.
    [[nodiscard]] virtual bool ready() const = 0;

    /// Whether that reason holds the sound now.
    [[nodiscard]] virtual bool holds(WakeHold reason) const = 0;

    /// Step 5: the volume of the chip as last read; none when not known.
    [[nodiscard]] virtual std::optional<core::VolumeLevel> volume()
        const = 0;
};

/// Why the wake was refused (step 6).
enum class WakeRefusal : std::uint8_t {
    Restarting,
    BatteryCritical,
    Stopping,
    Failed,
};

/// Step 6: the same road as a play takes. It admits the request and lifts
/// the standby; the alarm never lifts it by itself.
// uses-cert: stamp GOLD 8700-CA90-49B6-D13C
class IAlarmWake {
public:
    /// Lets the concrete starter release its resources.
    virtual ~IAlarmWake() = default;

    /// Wakes the radio for the station, none meaning the beep.
    [[nodiscard]] virtual std::expected<void, WakeRefusal> wake(
        const std::optional<TuneTarget>& target,
        core::Instant<core::ms> now) = 0;
};

}  // namespace svc
