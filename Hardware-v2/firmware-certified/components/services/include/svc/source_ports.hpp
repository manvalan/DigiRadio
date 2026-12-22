// uses-cert: stamp-file GOLD D56D-1F95-5867-E23E
/// @file
/// Ports the source selection drives, and the errors of a selection.
#pragma once

#include <cstdint>
#include <expected>

#include "core/power_epoch.hpp"
#include "svc/audio_source.hpp"
#include "svc/volume_port.hpp"

namespace svc {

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
};

/// Connects one source to the audio output.
// uses-cert: stamp GOLD E02D-8A9C-59B6-FB3D
class ISourceRoute {
public:
    /// Lets the concrete route release its resources.
    virtual ~ISourceRoute() = default;

    /// Routes the given source to the output.
    [[nodiscard]] virtual std::expected<void, SourceError> route(
        AudioSource source) = 0;
};

/// Silences the audio output and restores it.
// uses-cert: stamp GOLD 4E98-1946-515B-2622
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
// uses-cert: stamp GOLD 2A84-54A4-B981-FE21
class IAnalogStatus {
public:
    /// Lets the concrete status release its resources.
    virtual ~IAnalogStatus() = default;

    /// True while the analog supply is on.
    [[nodiscard]] virtual bool analogOn() const = 0;

    /// The epoch of the supply; it changes at every new switch-on.
    [[nodiscard]] virtual core::PowerEpoch powerCycles() const = 0;
};

/// Lets real time pass.
// uses-cert: stamp GOLD 2100-490B-8741-68F0
class IWait {
public:
    /// Lets the concrete wait release its resources.
    virtual ~IWait() = default;

    /// Returns only after at least this many milliseconds.
    virtual void wait(std::uint32_t ms) = 0;
};

/// The ports the source selection drives; all must outlive the selector.
// uses-cert: stamp GOLD F425-251F-5627-3A37
struct SourcePorts {
    /// Connects the chosen source.
    ISourceRoute& route;
    /// Silences the output during a change.
    IMute& mute;
    /// Says whether the analog supply is on.
    const IAnalogStatus& analog;
    /// Lets the mute settle.
    IWait& wait;
    /// Sets the volume of a DSP just powered.
    IVolume& volume;
    /// The volume to set, before the start-up ceiling.
    const IChosenVolume& chosen;
};

}  // namespace svc
