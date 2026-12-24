// uses-cert: stamp-file GOLD 0B14-B481-D4A5-3190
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

// uses-cert: stamp GOLD 53A9-EFCF-3DDB-2E6B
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

// uses-cert: stamp GOLD E297-E3DE-23B1-0F7D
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

// uses-cert: stamp GOLD 9828-92A4-FBDF-CA67
platform::PlatformStatus FsMount::formatDecided()
{
    const platform::PlatformStatus formatted = volume_.format(state_.target);
    if (!formatted) {
        state_.reason = FsReason::FormatFailed;
        return formatted;
    }
    return mountDecided();
}

// uses-cert: stamp GOLD E01F-5B83-A6AE-CE66
bool FsMount::blankToFormat() const
{
    if (blankTried_ || state_.reason != FsReason::MountFailed) {
        return false;
    }
    return volume_.content(state_.target) == FsContent::Blank;
}

// uses-cert: stamp GOLD 4B50-97C9-D2F0-1EBC
platform::PlatformStatus FsMount::formatBlank()
{
    if (!blankToFormat()) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    blankTried_ = true;
    return formatDecided();
}

// uses-cert: stamp GOLD 4C02-9C74-A41A-8AB7
bool FsMount::mounted() const noexcept
{
    return state_.target != FsTarget::None && state_.reason == FsReason::None;
}

// uses-cert: stamp GOLD 0E9F-8C0C-F8C4-295A
bool FsMount::volumeMissing() const noexcept
{
    return state_.reason == FsReason::MountFailed ||
           state_.reason == FsReason::FormatFailed;
}

// uses-cert: stamp GOLD D2A3-C9C9-AE3A-F1D5
FsDiag FsMount::diag() const noexcept
{
    const Verdict verdict =
        state_.reason == FsReason::None ? Verdict::Pass : Verdict::Fail;
    return {verdict, state_.reason, state_.target, readId_};
}

// uses-cert: stamp GOLD E2BF-B83F-EBE5-8D8E
platform::PlatformStatus FsMount::mountDecided()
{
    const platform::PlatformStatus mounted = volume_.mount(state_.target);
    state_.reason = mounted ? FsReason::None : FsReason::MountFailed;
    return mounted;
}

}  // namespace storage
