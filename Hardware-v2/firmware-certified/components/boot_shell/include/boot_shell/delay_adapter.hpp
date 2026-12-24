// uses-cert: stamp-file GOLD 8D5F-854E-3557-E27F
/// @file
/// Wait of the boot path, done through the delay seam.
#pragma once

#include <cstdint>

#include "boot/delay.hpp"
#include "boot_shell/esp_delay_api.hpp"

namespace boot_shell {

/// Delay of the boot path over the delay seam, which must outlive it.
// uses-cert: stamp GOLD 6D74-9C0F-544C-848A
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
