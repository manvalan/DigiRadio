// uses-cert: stamp-file GOLD 3A64-F8DB-FA31-1B8F
/// @file
/// Decides where the board filesystem lives from the identity of U3, and
/// mounts it there. Only a blank part is formatted without a person's
/// command.
#pragma once

#include <cstdint>
#include <optional>

#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "storage/fs_volume.hpp"
#include "storage/jedec_id.hpp"
#include "storage/u3_probe.hpp"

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
    /// Nothing answers where U3 should be, so there is no volume.
    Absent,
    /// The bus failed while U3 was read.
    ReadFailed,
    /// U3 stayed busy.
    Busy,
    /// The target did not mount.
    MountFailed,
    /// The commanded format failed.
    FormatFailed,
    /// A known part is blank and waits for its format, which no update, low
    /// battery or trial of the image may let run yet. Not a failed mount.
    BlankWaiting,
    /// A format was cut half way: the part waits for it to run again, as a
    /// blank one does. Nothing a person could want is left on it.
    FormatInterrupted,
};

/// Target of the filesystem and, when there is none, why.
// uses-cert: stamp GOLD 1C57-7D41-B879-25D1
struct FsDecision {
    /// Where to mount.
    FsTarget target;
    /// None unless the target is None.
    FsReason reason;
};

/// Result of the filesystem diagnostic.
// uses-cert: stamp GOLD 6186-F680-C7EC-1FFF
struct FsDiag {
    /// Pass only when the target is mounted.
    Verdict verdict;
    /// None when the verdict is Pass.
    FsReason reason;
    /// The decided target, mounted only on Pass.
    FsTarget target;
    /// The ID read from U3; nothing before a read that answered.
    std::optional<JedecId> readId;
};

/// Target for the part found where U3 should be.
[[nodiscard]] FsDecision decideFsTarget(FlashPart u3) noexcept;

/// True when the reason says a known part whose volume waits for a format:
/// blank, cut half way, not mounting or failed to format. The chip itself is
/// sound; the other reasons say the part is absent, wrong or not read.
[[nodiscard]] bool waitsForFormat(FsReason reason) noexcept;

/// Mounts the board filesystem on the target that U3 calls for. The only
/// format without a person is formatUnattended, once for the life of the
/// object.
// uses-cert: stamp GOLD EDAE-1D18-5D51-C877
class FsMount {
public:
    /// Works on the given volume, which must outlive this object.
    // uses-cert: stamp GOLD A5CF-B34B-033D-D4C0
    explicit FsMount(IFsVolume& volume) noexcept : volume_{volume} {}

    /// Decides the target from the probe of U3 and mounts it. With no
    /// target it calls no volume and fails: Driver for a failed read, Busy
    /// for a busy part, BadArgument otherwise. A failed mount returns the
    /// error of the volume and is not followed by a format. While a volume
    /// is mounted it fails with Busy and changes nothing.
    [[nodiscard]] platform::PlatformStatus mountFor(const U3Probe& probe);

    /// Formats the decided target, then mounts it. It erases the files, so
    /// it asks for a person's command: a stored preference or an alarm is
    /// Denied. It acts only while the volume of a known part is missing,
    /// after a failed mount or format; otherwise, also before mountFor, it
    /// calls nothing and fails with BadArgument.
    [[nodiscard]] platform::PlatformStatus formatOnCommand(
        const platform::ExplicitCommand& command);

    /// Whether formatUnattended would act: the volume of a known part did not
    /// mount, none was formatted this way yet and the part reads blank. It
    /// reads U3 only in the first two cases.
    [[nodiscard]] bool unattendedToFormat() const;

    /// Why the part waits for a format without a person: BlankWaiting for a
    /// blank part, FormatInterrupted for a format that was cut. Nothing when
    /// formatUnattended would not act. It reads U3 like unattendedToFormat.
    [[nodiscard]] std::optional<FsReason> unattendedReason() const;

    /// Formats a blank part, then mounts it. It needs no command, because
    /// nothing is lost. When unattendedToFormat is false it fails with
    /// BadArgument and writes nothing.
    [[nodiscard]] platform::PlatformStatus formatUnattended();

    /// Verdict, reason, target and ID of the last operation.
    [[nodiscard]] FsDiag diag() const noexcept;

private:
    /// Whether the target is mounted.
    [[nodiscard]] bool mounted() const noexcept;

    /// Whether there is a target whose volume did not come up.
    [[nodiscard]] bool volumeMissing() const noexcept;

    [[nodiscard]] platform::PlatformStatus mountDecided();

    /// Formats the decided target and mounts it.
    [[nodiscard]] platform::PlatformStatus formatDecided();

    IFsVolume& volume_;
    FsDecision state_{FsTarget::None, FsReason::NotRun};
    std::optional<JedecId> readId_;
    bool blankTried_{false};
};

}  // namespace storage
