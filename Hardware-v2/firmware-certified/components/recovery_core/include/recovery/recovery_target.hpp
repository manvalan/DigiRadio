// uses-cert: stamp-file GOLD 6AEB-6A08-5D06-DA5E
/// @file
/// Which slot the recovery image is written to.
#pragma once

#include <expected>

#include "boot/slot_info.hpp"
#include "recovery/install_refusal.hpp"

namespace recovery {

/// The rule of the installer's slot: the one that is not running, only if
/// it holds a recovery image or nothing. It is apart from the rule of the
/// uploads (boot::OtaTargetSelector), which never write a recovery slot.
// uses-cert: stamp GOLD A576-2FFE-443B-20F9
class RecoveryTarget {
public:
    /// The index of the slot to write, or the reason for refusing.
    [[nodiscard]] static std::expected<core::SlotIndex, InstallRefusal> select(
        const boot::SlotInfo& slot0, const boot::SlotInfo& slot1) noexcept;
};

}  // namespace recovery
