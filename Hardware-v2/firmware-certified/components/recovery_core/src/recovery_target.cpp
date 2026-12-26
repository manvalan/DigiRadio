// uses-cert: stamp-file GOLD 6868-F951-2DDC-EDA3
/// @file
/// The rule of the installer's slot.

#include "recovery/recovery_target.hpp"

namespace recovery {

// uses-cert: stamp GOLD 11E9-CE64-E664-B738
std::expected<RecoverySlot, InstallRefusal> RecoveryTarget::select(
    const boot::SlotInfo& slot0, const boot::SlotInfo& slot1) noexcept
{
    if (slot0.isRunning() == slot1.isRunning()) {
        return std::unexpected(InstallRefusal::TargetRunning);
    }
    const boot::SlotInfo& other = slot0.isRunning() ? slot1 : slot0;
    if (other.content() == boot::SlotContent::Production) {
        return std::unexpected(InstallRefusal::TargetProduction);
    }
    return RecoverySlot(other.index());
}

}  // namespace recovery
