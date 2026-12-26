// uses-cert: stamp-file GOLD 535C-B4CE-79F6-BC50
/// @file
/// Ports the source selection drives, and the errors of a selection.
#pragma once

#include <cstdint>
#include <expected>

#include "core/power_epoch.hpp"
#include "core/quantity.hpp"
#include "svc/audio_source.hpp"
#include "svc/volume_port.hpp"

namespace svc {

class ISwitchPolicy;

/// Why a source selection did not fully succeed.
enum class SourceError : std::uint8_t {
    AnalogOff,
    MuteFailed,
    RouteFailed,
    UnmuteFailed,
    /// The source cannot be listened to with this hardware role.
    Unavailable,
    /// The start-up volume could not be set; the output stays muted.
    VolumeFailed,
    /// The profile of the source could not be applied; the source is heard.
    ProfileFailed,
    /// The sound is held and the route was not asked of the chip: the old
    /// source stays. One value for each reason, last, in their order.
    HeldStopping,
    HeldSleepFade,
    HeldDspDownload,
    HeldOta,
    HeldRestart,
    HeldStandby,
};

/// Whether the failure is a held sound.
// uses-cert: stamp GOLD 8F83-C533-57A4-32F9
[[nodiscard]] constexpr bool isHeld(SourceError error) noexcept
{
    return error >= SourceError::HeldStopping;
}

/// Connects one source to the audio output.
// uses-cert: stamp GOLD 9275-1D09-52A4-B994
class ISourceRoute {
public:
    /// Lets the concrete route release its resources.
    virtual ~ISourceRoute() = default;

    /// Routes the given source to the output.
    [[nodiscard]] virtual std::expected<void, SourceError> route(
        AudioSource source) = 0;
};

/// Silences the audio output and restores it.
// uses-cert: stamp GOLD 8705-4FCE-03C5-235B
class IMute {
public:
    /// Lets the concrete mute release its resources.
    virtual ~IMute() = default;

    /// Silences the output.
    [[nodiscard]] virtual std::expected<void, SourceError> mute() = 0;

    /// Restores the output.
    [[nodiscard]] virtual std::expected<void, SourceError> unmute() = 0;
};

/// Tells whether the analog supply is on. It cannot switch it.
// uses-cert: stamp GOLD 1FE5-57D9-3F4F-D604
class IAnalogStatus {
public:
    /// Lets the concrete status release its resources.
    virtual ~IAnalogStatus() = default;

    /// True while the analog supply is on.
    [[nodiscard]] virtual bool analogOn() const = 0;

    /// Which power-on of the supply is the current one.
    [[nodiscard]] virtual core::PowerEpoch powerEpoch() const = 0;
};

/// Lets real time pass.
// uses-cert: stamp GOLD 2D13-45B5-9305-52D6
class IWait {
public:
    /// Lets the concrete wait release its resources.
    virtual ~IWait() = default;

    /// Returns only after at least this long.
    virtual void wait(core::Delay<core::ms> time) = 0;
};

/// Gives the output the sound profile of a source.
// uses-cert: stamp GOLD DA81-2A21-ED3A-4143
class ISourceProfile {
public:
    /// Lets the concrete profile release its resources.
    virtual ~ISourceProfile() = default;

    /// Applies the profile of the source once it is routed; whether the
    /// output is muted meanwhile is up to the switch policy.
    [[nodiscard]] virtual std::expected<void, SourceError> apply(
        AudioSource source) = 0;
};

/// The ports the source selection drives; all must outlive the selector.
// uses-cert: stamp GOLD 1B0A-5672-A299-BBFE
struct SourcePorts {
    /// Connects the chosen source.
    ISourceRoute& route;
    /// Silences the output, for standby and as the policy asks.
    IMute& mute;
    /// Says whether the analog supply is on.
    const IAnalogStatus& analog;
    /// What happens to the output around a new route.
    ISwitchPolicy& switching;
    /// Sets the volume of a DSP just powered.
    IVolume& volume;
    /// The volume to set, before the start-up ceiling.
    const IChosenVolume& chosen;
    /// Shapes the sound of the source just routed.
    ISourceProfile& profile;
};

}  // namespace svc
