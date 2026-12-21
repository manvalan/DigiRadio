// uses-cert: stamp-file GOLD 013B-700F-4B32-B8DC
/// @file
/// Port that applies a volume to the output.
#pragma once

#include <cstdint>
#include <expected>

namespace svc {

/// Why a volume was not applied.
enum class VolumeError : std::uint8_t { NotReady, Failed, Timeout };

/// The master volume of the output. Applying it records nothing, so a fade
/// or an alarm never becomes the volume the listener chose.
// uses-cert: stamp GOLD 5AD7-D362-2388-64A9
class IVolume {
public:
    /// Lets the concrete volume release its resources.
    virtual ~IVolume() = default;

    /// Applies the volume, in dB.
    [[nodiscard]] virtual std::expected<void, VolumeError> setVolume(
        int volumeDb) = 0;
};

}  // namespace svc
