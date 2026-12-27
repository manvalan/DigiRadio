// uses-cert: stamp-file GOLD 64E7-6AF0-4EEF-58DE
/// @file
/// Seam to the board filesystem: where it can live and what can be done
/// with it. The shell over the real filesystem implements it.
#pragma once

#include <cstdint>
#include <expected>

#include "core/bounded.hpp"
#include "core/quantity.hpp"
#include "platform/platform_error.hpp"

namespace storage {

/// Place where the board filesystem lives.
enum class FsTarget : std::uint8_t {
    /// The external flash U3.
    ExternalFlash,
    /// No place: nothing may be mounted or formatted.
    None,
};

/// What a look at the sampled zones of a target found.
enum class FsContent : std::uint8_t {
    /// Every sampled byte is erased.
    Blank,
    /// Something is stored there.
    Written,
    /// The superblocks are erased and a later sample is not: what a format
    /// that erases forward leaves when it is cut. No volume has this shape.
    PrefixErased,
};

/// Room of a mounted volume; what is used never exceeds the total.
// uses-cert: stamp GOLD 7530-E179-DF16-36ED
class FsUsage {
public:
    /// The figures, or AboveMax when used is larger than total.
    // uses-cert: stamp GOLD 4052-2050-4ED3-7D6D
    [[nodiscard]] static std::expected<FsUsage, core::RangeError> make(
        core::Size<core::bytes> total,
        core::Size<core::bytes> used) noexcept
    {
        if (used > total) {
            return std::unexpected{core::RangeError::AboveMax};
        }
        return FsUsage{total, used};
    }

    /// Bytes the volume can hold.
    // uses-cert: stamp GOLD D766-21D6-0CB1-EC40
    [[nodiscard]] core::Size<core::bytes> total() const noexcept
    {
        return total_;
    }

    /// Bytes taken.
    // uses-cert: stamp GOLD C412-88E2-57E3-D1DF
    [[nodiscard]] core::Size<core::bytes> used() const noexcept
    {
        return used_;
    }

    /// Bytes still free.
    // uses-cert: stamp GOLD 7FFB-B482-C83E-7DE9
    [[nodiscard]] core::Size<core::bytes> free() const noexcept
    {
        return total_ - used_;
    }

private:
    // uses-cert: stamp GOLD DA6B-128E-9A31-B36A
    FsUsage(core::Size<core::bytes> total,
            core::Size<core::bytes> used) noexcept
        : total_{total}, used_{used}
    {
    }

    core::Size<core::bytes> total_;
    core::Size<core::bytes> used_;
};

/// Filesystem volume on one of the targets.
// uses-cert: stamp GOLD 8F38-8B15-FE5B-FBC8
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

    /// Looks at the sampled zones of the target. It reads and never
    /// writes; a target that cannot be read is an error.
    [[nodiscard]] virtual platform::PlatformResult<FsContent> content(
        FsTarget target) = 0;

    /// Room of the mounted volume; fails while nothing is mounted.
    [[nodiscard]] virtual platform::PlatformResult<FsUsage> usage()
        const = 0;
};

}  // namespace storage
