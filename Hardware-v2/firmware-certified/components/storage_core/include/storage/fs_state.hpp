// uses-cert: stamp-file GOLD 59A9-EAFE-04F6-21FF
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

/// The last published state.
// uses-cert: stamp GOLD D3DB-23A7-408F-36E5
struct FsSnapshot {
    /// The phase.
    FsState state{FsState::Starting};
    /// Target, reason and ID of the mount.
    FsDiag diag{Verdict::Fail, FsReason::NotRun, FsTarget::None, {}};
    /// Room of the volume, while it is mounted.
    std::optional<FsUsage> usage;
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
};

}  // namespace storage
