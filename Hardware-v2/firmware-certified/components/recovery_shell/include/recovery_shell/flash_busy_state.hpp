// uses-cert: stamp-file GOLD 11C9-E1ED-F937-9203
/// @file
/// Whether the flash is busy, as the rest of the firmware asks it.
#pragma once

#include "boot/wifi_roaming.hpp"
#include "recovery_shell/slot_claim.hpp"

namespace recovery_shell {

/// What roaming, the access point, the battery cut-off and the filesystem
/// of U3 stop for, asked as the state of an update.
// uses-cert: stamp GOLD E086-C5C4-DF60-BC4E
class FlashBusyState final : public boot::IOtaState {
public:
    /// Both sources must outlive this object.
    FlashBusyState(const boot::IOtaState& update,
                   const SlotClaim& claim) noexcept;

    /// True while an update is being received, and while the installer of
    /// the recovery image is at work, its download included.
    [[nodiscard]] bool inProgress() const override;

private:
    const boot::IOtaState& update_;
    const SlotClaim& claim_;
};

}  // namespace recovery_shell
