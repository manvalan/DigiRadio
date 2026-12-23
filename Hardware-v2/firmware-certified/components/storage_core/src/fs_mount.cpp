// uses-cert: stamp-file GOLD 43F1-D5EE-DE21-5445
/// @file
/// Choice of the filesystem target and its mount.
#include "storage/fs_mount.hpp"

#include <expected>

namespace storage {

// uses-cert: stamp GOLD 46F5-6641-5DE0-B949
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
// uses-cert: stamp GOLD 0E03-1B0F-9569-340A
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
// uses-cert: stamp GOLD BDE1-3C38-E60A-3E1D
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

// uses-cert: stamp GOLD 2BDC-79FE-19FE-13AD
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

// uses-cert: stamp GOLD A7D0-A22A-0A7A-702A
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

// uses-cert: stamp GOLD 3B5F-D485-83E8-05DB
platform::PlatformStatus FsMount::formatDecided()
{
    const platform::PlatformStatus formatted = volume_.format(state_.target);
    if (!formatted) {
        state_.reason = FsReason::FormatFailed;
        return formatted;
    }
    return mountDecided();
}

// uses-cert: stamp GOLD 95D4-0416-B4D2-42B4
bool FsMount::blankToFormat() const
{
    if (blankTried_ || state_.reason != FsReason::MountFailed) {
        return false;
    }
    return volume_.content(state_.target) == FsContent::Blank;
}

// uses-cert: stamp GOLD 78C8-F5D9-39C0-0240
platform::PlatformStatus FsMount::formatBlank()
{
    if (!blankToFormat()) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    blankTried_ = true;
    return formatDecided();
}

// uses-cert: stamp GOLD 7C79-0FFB-70A4-BB64
bool FsMount::mounted() const noexcept
{
    return state_.target != FsTarget::None && state_.reason == FsReason::None;
}

// uses-cert: stamp GOLD F204-DFBA-D562-F604
bool FsMount::volumeMissing() const noexcept
{
    return state_.reason == FsReason::MountFailed ||
           state_.reason == FsReason::FormatFailed;
}

// uses-cert: stamp GOLD FBB6-5DEF-A3BB-DB87
FsDiag FsMount::diag() const noexcept
{
    const Verdict verdict =
        state_.reason == FsReason::None ? Verdict::Pass : Verdict::Fail;
    return {verdict, state_.reason, state_.target, readId_};
}

// uses-cert: stamp GOLD 203F-9274-A860-13B8
platform::PlatformStatus FsMount::mountDecided()
{
    const platform::PlatformStatus mounted = volume_.mount(state_.target);
    state_.reason = mounted ? FsReason::None : FsReason::MountFailed;
    return mounted;
}

}  // namespace storage
