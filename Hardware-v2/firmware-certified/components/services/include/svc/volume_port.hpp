// uses-cert: stamp-file GOLD 36D2-C64A-1B41-CBA2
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
// uses-cert: stamp GOLD B9A3-A4F7-28AC-BAD5
class IVolume {
public:
    /// Lets the concrete volume release its resources.
    virtual ~IVolume() = default;

    /// Sets the volume.
    [[nodiscard]] virtual std::expected<void, VolumeError> setVolume(
        core::VolumeLevel volume) = 0;
};

/// The volume the listener chose. It cannot change it.
// uses-cert: stamp GOLD 800D-0A23-7D53-9F4F
class IChosenVolume {
public:
    /// Lets the concrete view release its resources.
    virtual ~IChosenVolume() = default;

    /// The chosen volume.
    [[nodiscard]] virtual core::VolumeLevel volume() const = 0;
};

}  // namespace svc
