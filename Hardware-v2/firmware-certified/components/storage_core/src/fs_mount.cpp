// uses-cert: stamp-file GOLD 0911-0906-695F-B110
/// @file
/// Choice of the filesystem target and its mount.
#include "storage/fs_mount.hpp"

#include <expected>

namespace storage {

// uses-cert: stamp GOLD BE97-E8A9-1395-E4D6
FsDecision decideFsTarget(FlashPart u3) noexcept
{
    if (u3 == FlashPart::Gd25q128 || u3 == FlashPart::W25q128jv) {
        return {FsTarget::ExternalFlash, FsReason::None};
    }
    if (u3 == FlashPart::Absent) {
        return {FsTarget::None, FsReason::Absent};
    }
    if (u3 == FlashPart::W25q16jw) {
        return {FsTarget::None, FsReason::WrongPart};
    }
    return {FsTarget::None, FsReason::UnknownPart};
}

// uses-cert: stamp GOLD 8A66-7488-61C5-D109
bool waitsForFormat(FsReason reason) noexcept
{
    switch (reason) {
    case FsReason::MountFailed:
    case FsReason::FormatFailed:
    case FsReason::BlankWaiting:
    case FsReason::FormatInterrupted:
        return true;
    default:
        return false;
    }
}

namespace {

/// Decision for the probe: only a completed read can name a target.
// uses-cert: stamp GOLD 99A0-F49E-FEBF-8DAA
FsDecision decisionFor(const U3Probe& probe) noexcept
{
    if (probe.status() == ProbeStatus::Busy) {
        return {FsTarget::None, FsReason::Busy};
    }
    const std::optional<JedecId> id = probe.id();
    if (!id) {
        return {FsTarget::None, FsReason::ReadFailed};
    }
    return decideFsTarget(identify(*id));
}

/// The error that goes with a decision without a target.
// uses-cert: stamp GOLD 2B7B-9EFC-A693-B59F
platform::PlatformError errorFor(FsReason reason) noexcept
{
    if (reason == FsReason::ReadFailed) {
        return platform::PlatformError::Driver;
    }
    if (reason == FsReason::Busy) {
        return platform::PlatformError::Busy;
    }
    return platform::PlatformError::BadArgument;
}

}  // namespace

// uses-cert: stamp GOLD 36C7-CAB7-C95A-E466
platform::PlatformStatus FsMount::mountFor(const U3Probe& probe)
{
    if (mounted()) {
        return std::unexpected{platform::PlatformError::Busy};
    }
    readId_ = probe.id();
    state_ = decisionFor(probe);
    if (state_.target == FsTarget::None) {
        return std::unexpected{errorFor(state_.reason)};
    }
    return mountDecided();
}

// uses-cert: stamp GOLD 39EE-5FCD-74C1-7105
platform::PlatformStatus FsMount::formatOnCommand(
    const platform::ExplicitCommand& command)
{
    if (!platform::isPersonCommand(command.source())) {
        return std::unexpected{platform::PlatformError::Denied};
    }
    if (!volumeMissing()) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    return formatDecided();
}

// uses-cert: stamp GOLD C124-9774-0144-5CB9
platform::PlatformStatus FsMount::formatDecided()
{
    const platform::PlatformStatus formatted = volume_.format(state_.target);
    if (!formatted) {
        state_.reason = FsReason::FormatFailed;
        return formatted;
    }
    return mountDecided();
}

// uses-cert: stamp GOLD 8F3F-8C49-C1C5-D1C6
bool FsMount::unattendedToFormat() const
{
    return unattendedReason().has_value();
}

/// Only what holds nothing a person could want: a blank part, or one whose
/// format was cut. A volume that is written and does not mount waits for a
/// person.
// uses-cert: stamp GOLD 058E-5C0F-CF9A-A9E6
std::optional<FsReason> FsMount::unattendedReason() const
{
    if (blankTried_ || state_.reason != FsReason::MountFailed) {
        return std::nullopt;
    }
    const auto content = volume_.content(state_.target);
    if (content == FsContent::Blank) {
        return FsReason::BlankWaiting;
    }
    if (content == FsContent::PrefixErased) {
        return FsReason::FormatInterrupted;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 0EEE-EB24-D592-EB49
platform::PlatformStatus FsMount::formatUnattended()
{
    if (!unattendedToFormat()) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    blankTried_ = true;
    return formatDecided();
}

// uses-cert: stamp GOLD 1EFE-0A54-09EA-E6D3
bool FsMount::mounted() const noexcept
{
    return state_.target != FsTarget::None && state_.reason == FsReason::None;
}

// uses-cert: stamp GOLD 4A16-6AE7-4A89-3828
bool FsMount::volumeMissing() const noexcept
{
    return state_.reason == FsReason::MountFailed ||
           state_.reason == FsReason::FormatFailed;
}

// uses-cert: stamp GOLD C5FE-33AB-8212-E69D
FsDiag FsMount::diag() const noexcept
{
    const Verdict verdict =
        state_.reason == FsReason::None ? Verdict::Pass : Verdict::Fail;
    return {verdict, state_.reason, state_.target, readId_};
}

// uses-cert: stamp GOLD 3AD9-7B5D-0202-6CEB
platform::PlatformStatus FsMount::mountDecided()
{
    const platform::PlatformStatus mounted = volume_.mount(state_.target);
    state_.reason = mounted ? FsReason::None : FsReason::MountFailed;
    return mounted;
}

}  // namespace storage
