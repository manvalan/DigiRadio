// uses-cert: stamp-file GOLD 324D-BD25-DA2F-4BA0
/// @file
/// Choice of the filesystem target and its mount.
#include "storage/fs_mount.hpp"

#include <expected>

namespace storage {

// uses-cert: stamp GOLD B698-E5D9-41B1-1E4D
FsDecision decideFsTarget(FlashPart u3) noexcept
{
    if (u3 == FlashPart::Gd25q128 || u3 == FlashPart::W25q128jv) {
        return {FsTarget::ExternalFlash, FsReason::None};
    }
    if (u3 == FlashPart::Absent) {
        return {FsTarget::InternalPartition, FsReason::None};
    }
    if (u3 == FlashPart::W25q16jw) {
        return {FsTarget::None, FsReason::WrongPart};
    }
    return {FsTarget::None, FsReason::UnknownPart};
}

// uses-cert: stamp GOLD 3C36-C93A-F640-FC5F
platform::PlatformStatus FsMount::mountFor(const JedecId& u3Read)
{
    readId_ = u3Read;
    state_ = decideFsTarget(identify(u3Read));
    if (state_.target == FsTarget::None) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    return mountDecided();
}

// uses-cert: stamp GOLD F515-3F0B-0CB8-5051
platform::PlatformStatus FsMount::formatOnCommand(
    const platform::ExplicitCommand& command)
{
    if (!platform::isPersonCommand(command.source())) {
        return std::unexpected{platform::PlatformError::Denied};
    }
    if (state_.target == FsTarget::None) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    const platform::PlatformStatus formatted = volume_.format(state_.target);
    if (!formatted) {
        state_.reason = FsReason::FormatFailed;
        return formatted;
    }
    return mountDecided();
}

// uses-cert: stamp GOLD B0A7-EF64-B203-4FAD
FsDiag FsMount::diag() const noexcept
{
    const Verdict verdict =
        state_.reason == FsReason::None ? Verdict::Pass : Verdict::Fail;
    return {verdict, state_.reason, state_.target, readId_};
}

// uses-cert: stamp GOLD 11C6-50CF-B56A-A374
platform::PlatformStatus FsMount::mountDecided()
{
    const platform::PlatformStatus mounted = volume_.mount(state_.target);
    state_.reason = mounted ? FsReason::None : FsReason::MountFailed;
    return mounted;
}

}  // namespace storage
