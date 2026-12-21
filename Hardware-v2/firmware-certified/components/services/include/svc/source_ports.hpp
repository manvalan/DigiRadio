// uses-cert: stamp-file GOLD 280C-FAB3-539E-57DF
/// @file
/// Ports the source selection drives, and the errors of a selection.
#pragma once

#include <expected>

#include "svc/audio_source.hpp"

namespace svc {

/// Why a source selection did not fully succeed.
enum class SourceError { AnalogOff, MuteFailed, RouteFailed, UnmuteFailed };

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
// uses-cert: stamp GOLD D562-F39A-A053-4AF4
class IAnalogStatus {
public:
    /// Lets the concrete status release its resources.
    virtual ~IAnalogStatus() = default;

    /// True while the analog supply is on.
    [[nodiscard]] virtual bool analogOn() const = 0;
};

}  // namespace svc
