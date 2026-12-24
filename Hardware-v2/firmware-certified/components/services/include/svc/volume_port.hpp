// uses-cert: stamp-file GOLD 3537-21CB-3515-D5E5
/// @file
/// Ports of the volume: what is set on the output and what was chosen.
#pragma once

#include <cstdint>
#include <expected>

#include "core/unit_ranges.hpp"

namespace svc {

/// Why the volume could not be set.
enum class VolumeError : std::uint8_t { NotReady, Failed, Timeout };

/// Sets the volume of the output.
// uses-cert: stamp GOLD 7DFA-54AB-1B5E-DE26
class IVolume {
public:
    /// Lets the concrete volume release its resources.
    virtual ~IVolume() = default;

    /// Sets the volume.
    [[nodiscard]] virtual std::expected<void, VolumeError> setVolume(
        core::VolumeLevel volume) = 0;
};

/// The volume the listener chose. It cannot change it.
// uses-cert: stamp GOLD E407-4ACE-4ACB-2628
class IChosenVolume {
public:
    /// Lets the concrete view release its resources.
    virtual ~IChosenVolume() = default;

    /// The chosen volume.
    [[nodiscard]] virtual core::VolumeLevel volume() const = 0;
};

}  // namespace svc
