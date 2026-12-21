// uses-cert: stamp-file GOLD 90D4-47DF-F911-A974
/// @file
/// Wait of the radio code, counted in whole RTOS ticks.
#pragma once

#include <cstdint>

#include "radio/time_seams.hpp"
#include "radio_shell/rtos_tick_api.hpp"

namespace radio_shell {

/// Delay of the radio over the tick seam, which must outlive it.
// uses-cert: stamp GOLD 4274-184B-3306-8E06
class RadioDelay final : public radio::IDelay {
public:
    /// Waits through the given seam.
    explicit RadioDelay(IRtosTickApi& rtos) noexcept;

    /// Waits ms rounded up to whole ticks: a non-zero wait is never 0 ticks.
    void waitMs(std::uint32_t ms) override;

private:
    IRtosTickApi& rtos_;
};

}  // namespace radio_shell
