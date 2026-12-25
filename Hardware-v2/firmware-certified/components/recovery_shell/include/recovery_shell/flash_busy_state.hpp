// uses-cert: stamp-file GOLD DEEA-DD2F-ECA9-0CFB
/// @file
/// Whether the flash is busy, as the rest of the firmware asks it.
#pragma once

#include "boot/wifi_roaming.hpp"

namespace recovery_shell {

/// What roaming, the access point, the battery cut-off and the filesystem
/// of U3 stop for, asked as the state of an update.
// uses-cert: stamp GOLD 97FB-6F55-2C91-841D
class FlashBusyState final : public boot::IOtaState {
public:
    /// The state of the update must outlive this object.
    explicit FlashBusyState(const boot::IOtaState& update) noexcept;

    /// True while an update is being received.
    [[nodiscard]] bool inProgress() const override;

private:
    const boot::IOtaState& update_;
};

}  // namespace recovery_shell
