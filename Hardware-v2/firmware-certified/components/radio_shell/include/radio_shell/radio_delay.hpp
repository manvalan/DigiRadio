// uses-cert: stamp-file GOLD 0395-E5B4-38D3-3167
/// @file
/// Wait of the radio code, counted in whole RTOS ticks.
#pragma once

#include <cstdint>

#include "radio/time_seams.hpp"
#include "radio_shell/rtos_tick_api.hpp"

namespace radio_shell {

/// Delay of the radio over the tick seam, which must outlive it.
// uses-cert: stamp GOLD F87B-CD83-EB38-6127
class RadioDelay final : public radio::IDelay {
public:
    /// Waits through the given seam.
    explicit RadioDelay(IRtosTickApi& rtos) noexcept;

    /// Waits at least ms: ms rounded up to whole ticks plus one, because n
    /// ticks of the RTOS last between n - 1 and n. Zero stays zero.
    void wait(core::Delay<core::ms> duration) override;

private:
    IRtosTickApi& rtos_;
};

}  // namespace radio_shell
