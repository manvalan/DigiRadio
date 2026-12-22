// uses-cert: stamp-file GOLD D10D-F24D-2DB8-36A5
/// @file
/// Wait of the boot path, done through the delay seam.
#pragma once

#include <cstdint>

#include "boot/delay.hpp"
#include "boot_shell/esp_delay_api.hpp"

namespace boot_shell {

/// Delay of the boot path over the delay seam, which must outlive it.
// uses-cert: stamp GOLD 7495-C854-85B1-A2D8
class DelayAdapter final : public boot::IDelay {
public:
    /// Waits through the given seam.
    explicit DelayAdapter(IEspDelayApi& seam) noexcept;

    /// Blocks for the given time.
    void wait(core::Delay<core::ms> duration) override;

private:
    IEspDelayApi& seam_;
};

}  // namespace boot_shell
