// uses-cert: stamp-file GOLD 501B-8F51-86EC-986B
/// @file
/// Wait of the boot path, done through the delay seam.
#pragma once

#include <cstdint>

#include "boot/delay.hpp"
#include "boot_shell/esp_delay_api.hpp"

namespace boot_shell {

/// Delay of the boot path over the delay seam, which must outlive it.
// uses-cert: stamp GOLD 7AB1-7DFF-B701-8CF9
class DelayAdapter final : public boot::IDelay {
public:
    /// Waits through the given seam.
    explicit DelayAdapter(IEspDelayApi& seam) noexcept;

    /// Blocks for the given number of milliseconds.
    void waitMs(std::uint32_t milliseconds) override;

private:
    IEspDelayApi& seam_;
};

}  // namespace boot_shell
