// uses-cert: stamp-file GOLD A7A3-A343-0EFC-47B4
/// @file
/// The rule of the installer's slot.

#include "recovery/recovery_target.hpp"

namespace recovery {

// uses-cert: stamp GOLD 665D-6C06-7F61-C8A8
std::expected<core::SlotIndex, InstallRefusal> RecoveryTarget::select(
    const boot::SlotInfo& slot0, const boot::SlotInfo& slot1) noexcept
{
    if (slot0.isRunning() == slot1.isRunning()) {
        return std::unexpected(InstallRefusal::TargetRunning);
    }
    const boot::SlotInfo& other = slot0.isRunning() ? slot1 : slot0;
    if (other.content() == boot::SlotContent::Production) {
        return std::unexpected(InstallRefusal::TargetProduction);
    }
    return other.index();
}

}  // namespace recovery
