// uses-cert: stamp-file GOLD 6690-BF7F-467E-DC9F
/// @file
/// What the filesystem service publishes and answers.
#pragma once

#include <cstdint>
#include <optional>

#include "storage/format_progress.hpp"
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
    /// The fs task did not start: nothing mounts until the next boot.
    TaskFailed,
};

/// Whether a file or room call of this boot failed on the volume.
enum class VolumeIo : std::uint8_t {
    /// None did.
    Sound,
    /// One did; it stays so until the next boot.
    Failed,
};

/// The last published state.
// uses-cert: stamp GOLD F34F-5C58-CDBB-7922
struct FsSnapshot {
    /// The phase.
    FsState state{FsState::Starting};
    /// Target, reason and ID of the mount.
    FsDiag diag{Verdict::Fail, FsReason::NotRun, FsTarget::None, {}};
    /// Room of the volume, while it is mounted.
    std::optional<FsUsage> usage;
    /// Failures of the volume seen since the boot.
    VolumeIo io{VolumeIo::Sound};
    /// The format that runs, while the state is Formatting.
    FormatReport format{};
    /// Why the last format of this boot that failed did; nothing if none.
    std::optional<platform::PlatformError> formatError;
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
