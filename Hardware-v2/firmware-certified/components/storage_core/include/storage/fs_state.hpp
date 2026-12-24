// uses-cert: stamp-file GOLD BF79-721E-2B2D-741A
/// @file
/// What the filesystem service publishes and answers.
#pragma once

#include <cstdint>
#include <optional>

#include "storage/fs_mount.hpp"
#include "storage/fs_volume.hpp"

namespace storage {

/// Phase of the filesystem.
enum class FsState : std::uint8_t {
    /// No mount was tried yet.
    Starting,
    /// The volume is there.
    Mounted,
    /// No volume: see the reason.
    Unavailable,
    /// A commanded format runs.
    Formatting,
};

/// Whether a file or room call of this boot failed on the volume.
enum class VolumeIo : std::uint8_t {
    /// None did.
    Sound,
    /// One did; it stays so until the next boot.
    Failed,
};

/// The last published state.
// uses-cert: stamp GOLD 8512-C031-27D3-6202
struct FsSnapshot {
    /// The phase.
    FsState state{FsState::Starting};
    /// Target, reason and ID of the mount.
    FsDiag diag{Verdict::Fail, FsReason::NotRun, FsTarget::None, {}};
    /// Room of the volume, while it is mounted.
    std::optional<FsUsage> usage;
    /// Failures of the volume seen since the boot.
    VolumeIo io{VolumeIo::Sound};
};

/// Why a format request is refused.
enum class FsRequestError : std::uint8_t {
    /// The command is not a person's.
    NotAPerson,
    /// There is no part to format.
    NoTarget,
    /// The volume is mounted: only a missing one is formatted.
    VolumeMounted,
    /// A format is already requested or running.
    AlreadyRunning,
    /// A firmware update is being received.
    OtaInProgress,
    /// The battery is too low: a cut format leaves a part neither blank nor
    /// mountable.
    BatteryLow,
};

}  // namespace storage
