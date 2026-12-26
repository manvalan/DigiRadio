// uses-cert: stamp-file GOLD E689-216F-888A-1DAB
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

// uses-cert: stamp GOLD 0E77-5D12-022F-393E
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

// uses-cert: stamp GOLD D58A-4C07-8527-35F5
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

// uses-cert: stamp GOLD C493-48D2-EF0A-85E4
platform::PlatformStatus FsMount::formatDecided()
{
    const platform::PlatformStatus formatted = volume_.format(state_.target);
    if (!formatted) {
        state_.reason = FsReason::FormatFailed;
        return formatted;
    }
    return mountDecided();
}

// uses-cert: stamp GOLD 1126-7B36-F2BE-3922
bool FsMount::unattendedToFormat() const
{
    if (blankTried_ || state_.reason != FsReason::MountFailed) {
        return false;
    }
    return volume_.content(state_.target) == FsContent::Blank;
}

// uses-cert: stamp GOLD F0BF-A663-F0B2-9323
platform::PlatformStatus FsMount::formatUnattended()
{
    if (!unattendedToFormat()) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    blankTried_ = true;
    return formatDecided();
}

// uses-cert: stamp GOLD 5A5D-DB59-6E2F-5B5C
bool FsMount::mounted() const noexcept
{
    return state_.target != FsTarget::None && state_.reason == FsReason::None;
}

// uses-cert: stamp GOLD 5E88-37F6-D160-3D05
bool FsMount::volumeMissing() const noexcept
{
    return state_.reason == FsReason::MountFailed ||
           state_.reason == FsReason::FormatFailed;
}

// uses-cert: stamp GOLD 13ED-60E5-2B78-0C1B
FsDiag FsMount::diag() const noexcept
{
    const Verdict verdict =
        state_.reason == FsReason::None ? Verdict::Pass : Verdict::Fail;
    return {verdict, state_.reason, state_.target, readId_};
}

// uses-cert: stamp GOLD 18B2-93D5-9C39-A3B9
platform::PlatformStatus FsMount::mountDecided()
{
    const platform::PlatformStatus mounted = volume_.mount(state_.target);
    state_.reason = mounted ? FsReason::None : FsReason::MountFailed;
    return mounted;
}

}  // namespace storage
