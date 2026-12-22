// uses-cert: stamp-file GOLD 7C0A-623D-E93B-49D6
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

// uses-cert: stamp GOLD E65B-DB61-AEBC-16E2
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

// uses-cert: stamp GOLD EECA-DD36-8162-9FFD
platform::PlatformStatus FsMount::formatOnCommand(
    const platform::ExplicitCommand& command)
{
    if (!platform::isPersonCommand(command.source())) {
        return std::unexpected{platform::PlatformError::Denied};
    }
    if (!volumeMissing()) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    const platform::PlatformStatus formatted = volume_.format(state_.target);
    if (!formatted) {
        state_.reason = FsReason::FormatFailed;
        return formatted;
    }
    return mountDecided();
}

// uses-cert: stamp GOLD 93B4-E867-7E45-ADC4
bool FsMount::mounted() const noexcept
{
    return state_.target != FsTarget::None && state_.reason == FsReason::None;
}

// uses-cert: stamp GOLD 12C4-D09F-6564-EB8E
bool FsMount::volumeMissing() const noexcept
{
    return state_.reason == FsReason::MountFailed ||
           state_.reason == FsReason::FormatFailed;
}

// uses-cert: stamp GOLD 157C-3638-9DEA-F688
FsDiag FsMount::diag() const noexcept
{
    const Verdict verdict =
        state_.reason == FsReason::None ? Verdict::Pass : Verdict::Fail;
    return {verdict, state_.reason, state_.target, readId_};
}

// uses-cert: stamp GOLD E279-D6F0-8F40-BF34
platform::PlatformStatus FsMount::mountDecided()
{
    const platform::PlatformStatus mounted = volume_.mount(state_.target);
    state_.reason = mounted ? FsReason::None : FsReason::MountFailed;
    return mounted;
}

}  // namespace storage
