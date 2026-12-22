// uses-cert: stamp-file GOLD 13E5-08EA-29C0-4044
/// @file
/// Ports of the volume: what is set on the output and what was chosen.
#pragma once

#include <cstdint>
#include <expected>

namespace svc {

/// Why the volume could not be set.
enum class VolumeError : std::uint8_t { NotReady, Failed, Timeout };

/// Sets the volume of the output.
// uses-cert: stamp GOLD 4A2A-D202-2BC1-45B4
class IVolume {
public:
    /// Lets the concrete volume release its resources.
    virtual ~IVolume() = default;

    /// Sets the volume, in dB.
    [[nodiscard]] virtual std::expected<void, VolumeError> setVolume(
        int db) = 0;
};

/// The volume the listener chose. It cannot change it.
// uses-cert: stamp GOLD 3D63-52B9-669B-8DCB
class IChosenVolume {
public:
    /// Lets the concrete view release its resources.
    virtual ~IChosenVolume() = default;

    /// The chosen volume, in dB.
    [[nodiscard]] virtual int volumeDb() const = 0;
};

}  // namespace svc
