// uses-cert: stamp-file GOLD 78BF-91B0-FEE4-0C7C
/// @file
/// Wait of the radio code, counted in whole RTOS ticks.
#pragma once

#include <cstdint>

#include "radio/time_seams.hpp"
#include "radio_shell/rtos_tick_api.hpp"

namespace radio_shell {

/// Delay of the radio over the tick seam, which must outlive it.
// uses-cert: stamp GOLD 77F7-87F2-A79C-FA2B
class RadioDelay final : public radio::IDelay {
public:
    /// Waits through the given seam.
    explicit RadioDelay(IRtosTickApi& rtos) noexcept;

    /// Waits at least ms: ms rounded up to whole ticks plus one, because n
    /// ticks of the RTOS last between n - 1 and n. Zero stays zero.
    void waitMs(std::uint32_t ms) override;

private:
    IRtosTickApi& rtos_;
};

}  // namespace radio_shell
