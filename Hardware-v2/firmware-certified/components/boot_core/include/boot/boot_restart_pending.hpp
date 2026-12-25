// uses-cert: stamp-file GOLD D3F4-1BEB-B551-AE5B
/// @file
/// The pending restart as the boot control knows it.
#pragma once

#include "boot/boot_control.hpp"
#include "core/restart_pending.hpp"

namespace boot {

/// Answers from restartState(): every restart the board asks for goes
/// through it, whether recovery, update or rejected image.
// uses-cert: stamp GOLD F765-E509-F9B9-2AE6
class BootRestartPending final : public core::IRestartPending {
public:
    /// The control must outlive this.
    explicit BootRestartPending(const IBootControl& control) noexcept;

    /// No only while the restart state is Idle.
    [[nodiscard]] core::RestartPending pending() const noexcept override;

private:
    const IBootControl& control_;
};

}  // namespace boot
