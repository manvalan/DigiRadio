// uses-cert: stamp-file GOLD 6262-0EE7-DBDB-5BB3
/// @file
/// Which slot the recovery image is written to.
#pragma once

#include <expected>

#include "boot/slot_info.hpp"
#include "recovery/install_refusal.hpp"

namespace recovery {

/// The slot the rule named for the recovery image. Only RecoveryTarget makes
/// one, so holding it proves the rule was asked.
// uses-cert: stamp GOLD 7C4F-9749-87C7-2A39
class RecoverySlot {
public:
    /// The index of the slot.
    // uses-cert: stamp GOLD CE17-5D84-5A15-FDD2
    [[nodiscard]] core::SlotIndex index() const noexcept { return index_; }

private:
    friend class RecoveryTarget;

    // uses-cert: stamp GOLD 5694-8BB7-E5F3-F2D1
    explicit RecoverySlot(core::SlotIndex index) noexcept : index_(index) {}

    core::SlotIndex index_;
};

/// The rule of the installer's slot: the one that is not running, only if
/// it holds a recovery image or nothing. It is apart from the rule of the
/// uploads (boot::OtaTargetSelector), which never write a recovery slot.
// uses-cert: stamp GOLD BE31-70D0-3F47-F08F
class RecoveryTarget {
public:
    /// The slot to write, or the reason for refusing.
    [[nodiscard]] static std::expected<RecoverySlot, InstallRefusal> select(
        const boot::SlotInfo& slot0, const boot::SlotInfo& slot1) noexcept;
};

}  // namespace recovery
