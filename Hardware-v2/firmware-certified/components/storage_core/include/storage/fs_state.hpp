// uses-cert: stamp-file GOLD 245B-6907-EC73-D100
/// @file
/// What the filesystem service publishes and answers.
#pragma once

#include <cstdint>
#include <optional>

#include "storage/fs_mount.hpp"
#include "storage/fs_timings.hpp"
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
// uses-cert: stamp GOLD DD4D-8890-9608-96CF
struct FsSnapshot {
    /// The phase.
    FsState state{FsState::Starting};
    /// Target, reason and ID of the mount.
    FsDiag diag{Verdict::Fail, FsReason::NotRun, FsTarget::None, {}};
    /// Room of the volume, while it is mounted.
    std::optional<FsUsage> usage;
    /// Failures of the volume seen since the boot.
    VolumeIo io{VolumeIo::Sound};
    /// What was measured of the mounts and formats.
    FsTimings timings{};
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

/// Whoever can say the published state.
// uses-cert: stamp GOLD C8CF-7DCB-A2CE-DAC4
class IFsStateSource {
public:
    /// Implementations are released through this interface.
    virtual ~IFsStateSource() = default;

    /// The latest state. It does not block on a mount or a format.
    [[nodiscard]] virtual FsSnapshot snapshot() const = 0;
};

}  // namespace storage
