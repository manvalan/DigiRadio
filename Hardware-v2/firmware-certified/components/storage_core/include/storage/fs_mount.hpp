// uses-cert: stamp-file GOLD CB24-22D4-EF00-E6B4
/// @file
/// Decides where the board filesystem lives from the identity of U3, and
/// mounts it there. Nothing formats without a person's command.
#pragma once

#include <cstdint>

#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "storage/fs_volume.hpp"
#include "storage/jedec_id.hpp"

namespace storage {

/// Why the filesystem diagnostic fails.
enum class FsReason : std::uint8_t {
    /// It does not fail.
    None,
    /// No mount was attempted yet.
    NotRun,
    /// U3 answers an ID that is not in the list of known parts.
    UnknownPart,
    /// U3 holds a known part that must not be used, as when U3 and U7 are
    /// swapped.
    WrongPart,
    /// The target did not mount.
    MountFailed,
    /// The commanded format failed.
    FormatFailed,
};

/// Target of the filesystem and, when there is none, why.
// uses-cert: stamp GOLD 4F5C-320E-C4B5-76EA
struct FsDecision {
    /// Where to mount.
    FsTarget target;
    /// None unless the target is None.
    FsReason reason;
};

/// Result of the filesystem diagnostic.
// uses-cert: stamp GOLD C49B-9D6C-C692-ABE7
struct FsDiag {
    /// Pass only when the target is mounted.
    Verdict verdict;
    /// None when the verdict is Pass.
    FsReason reason;
    /// The decided target, mounted only on Pass.
    FsTarget target;
    /// The ID read from U3; zero before the first mountFor.
    JedecId readId;
};

/// Target for the part found where U3 should be.
[[nodiscard]] FsDecision decideFsTarget(FlashPart u3) noexcept;

/// Mounts the board filesystem on the target that U3 calls for.
// uses-cert: stamp GOLD 00E7-D100-FFB9-421D
class FsMount {
public:
    /// Works on the given volume, which must outlive this object.
    // uses-cert: stamp GOLD 31C6-2BD1-01A3-6A10
    explicit FsMount(IFsVolume& volume) noexcept : volume_{volume} {}

    /// Decides the target from the ID read from U3 and mounts it. With no
    /// target it calls nothing and fails with BadArgument; a failed mount
    /// returns the error of the volume and is not followed by a format.
    [[nodiscard]] platform::PlatformStatus mountFor(const JedecId& u3Read);

    /// Formats the decided target, then mounts it. It erases the files, so
    /// it asks for a person's command: a stored preference or an alarm is
    /// Denied. With no target, also before mountFor, it calls nothing and
    /// fails with BadArgument.
    [[nodiscard]] platform::PlatformStatus formatOnCommand(
        const platform::ExplicitCommand& command);

    /// Verdict, reason, target and ID of the last operation.
    [[nodiscard]] FsDiag diag() const noexcept;

private:
    [[nodiscard]] platform::PlatformStatus mountDecided();

    IFsVolume& volume_;
    FsDecision state_{FsTarget::None, FsReason::NotRun};
    JedecId readId_{};
};

}  // namespace storage
