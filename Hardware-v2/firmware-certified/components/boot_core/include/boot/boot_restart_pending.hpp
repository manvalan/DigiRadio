// uses-cert: stamp-file GOLD EBEF-05AD-B9FB-0A49
/// @file
/// The pending restart as the boot control knows it.
#pragma once

#include "boot/boot_control.hpp"
#include "boot/restart_pending.hpp"

namespace boot {

/// Answers from restartState(): every restart the board asks for goes
/// through it, whether recovery, update or rejected image.
// uses-cert: stamp GOLD EDC5-4E0A-C5D6-69C3
class BootRestartPending final : public IRestartPending {
public:
    /// The control must outlive this.
    explicit BootRestartPending(const IBootControl& control) noexcept;

    /// No only while the restart state is Idle.
    [[nodiscard]] RestartPending pending() const noexcept override;

private:
    const IBootControl& control_;
};

}  // namespace boot
