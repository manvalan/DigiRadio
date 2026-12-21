// uses-cert: stamp-file GOLD 0189-37A5-ED4B-0089
/// @file
/// Seam to the board filesystem: where it can live and what can be done
/// with it. The shell over the real filesystem implements it.
#pragma once

#include <cstdint>

#include "platform/platform_error.hpp"

namespace storage {

/// Place where the board filesystem lives.
enum class FsTarget : std::uint8_t {
    /// The external flash U3.
    ExternalFlash,
    /// The partition of the internal flash.
    InternalPartition,
    /// No place: nothing may be mounted or formatted.
    None,
};

/// Filesystem volume on one of the targets.
// uses-cert: stamp GOLD 7406-8618-3D35-136A
class IFsVolume {
public:
    /// Implementations are released through this interface.
    virtual ~IFsVolume() = default;

    /// Mounts the filesystem of the target. It never formats, also when the
    /// mount fails.
    [[nodiscard]] virtual platform::PlatformStatus mount(FsTarget target) = 0;

    /// Erases the target and writes an empty filesystem. It leaves the
    /// target unmounted, also when it was mounted or when it fails.
    [[nodiscard]] virtual platform::PlatformStatus format(
        FsTarget target) = 0;
};

}  // namespace storage
