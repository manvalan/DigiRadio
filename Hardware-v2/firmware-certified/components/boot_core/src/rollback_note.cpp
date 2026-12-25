// uses-cert: stamp-file GOLD DC63-388A-195B-8EA7
/// @file
/// One note for each rolled back image.

#include "boot/rollback_note.hpp"

namespace boot {

namespace {

/// A rejection noted by the image itself already tells the rollback.
// uses-cert: stamp GOLD 70F3-430E-3C0F-5D3D
bool toldAlready(const ISafeSwitchNote& note) noexcept
{
    const auto held = note.read();
    return held && (*held == SafeSwitchReason::Rejected ||
                    *held == SafeSwitchReason::Rollback);
}

}  // namespace

// uses-cert: stamp GOLD EF64-98A5-4F7C-F4BC
void noteRollback(RollbackParts parts)
{
    const auto image = parts.other.rolledBack();
    if (!image) {
        return;
    }
    const auto noted = parts.seen.read(*image);
    if (!noted || *noted == RollbackNoted::Yes) {
        return;
    }
    if (!toldAlready(parts.note) &&
        !parts.note.record(SafeSwitchReason::Rollback)) {
        return;
    }
    static_cast<void>(parts.seen.record(*image));
}

}  // namespace boot
