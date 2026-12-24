// uses-cert: stamp-file GOLD BD93-BC7D-7F8C-E463
/// @file
/// Which slot the recovery image is written to.
#pragma once

#include <expected>

#include "boot/slot_info.hpp"
#include "recovery/install_refusal.hpp"

namespace recovery {

/// The slot the rule named for the recovery image. Only RecoveryTarget makes
/// one, so holding it proves the rule was asked.
// uses-cert: stamp GOLD B351-24EA-B2A0-0FFD
class RecoverySlot {
public:
    /// The index of the slot.
    // uses-cert: stamp GOLD F1CC-9304-C9EA-40D5
    [[nodiscard]] core::SlotIndex index() const noexcept { return index_; }

private:
    friend class RecoveryTarget;

    // uses-cert: stamp GOLD E5F5-4697-7BF4-212B
    explicit RecoverySlot(core::SlotIndex index) noexcept : index_(index) {}

    core::SlotIndex index_;
};

/// The rule of the installer's slot: the one that is not running, only if
/// it holds a recovery image or nothing. It is apart from the rule of the
/// uploads (boot::OtaTargetSelector), which never write a recovery slot.
// uses-cert: stamp GOLD 4B85-C755-4416-A128
class RecoveryTarget {
public:
    /// The slot to write, or the reason for refusing.
    [[nodiscard]] static std::expected<RecoverySlot, InstallRefusal> select(
        const boot::SlotInfo& slot0, const boot::SlotInfo& slot1) noexcept;
};

}  // namespace recovery
