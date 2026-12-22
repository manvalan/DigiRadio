// uses-cert: stamp-file GOLD 176F-0F19-3B3A-56F2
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
// uses-cert: stamp GOLD 2F40-AB98-07EC-8490
class IFsVolume {
public:
    /// Implementations are released through this interface.
    virtual ~IFsVolume() = default;

    /// Mounts the filesystem of the target. It never formats, also when the
    /// mount fails.
    [[nodiscard]] virtual platform::PlatformStatus mount(FsTarget target) = 0;

    /// Writes an empty filesystem on the target; every file is lost. How
    /// much of the flash it erases is the business of the filesystem, one
    /// block at a time and yielding between blocks. It leaves the target
    /// unmounted, also when it was mounted or when it fails.
    [[nodiscard]] virtual platform::PlatformStatus format(
        FsTarget target) = 0;
};

}  // namespace storage
