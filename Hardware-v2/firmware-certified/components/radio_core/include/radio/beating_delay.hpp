// uses-cert: stamp-file GOLD 21DE-D4B8-5C91-F5E0
/// @file
/// A pause that shows the radio task is alive.
#pragma once

#include <cstdint>

#include "radio/alive.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Delay of the waiters and of the boot of the chip: it beats after every
/// pause, so a wait of many polls never leaves the watchdog unfed. A boot
/// or a tune of several seconds stays below the heartbeat timeout.
// uses-cert: stamp GOLD 1E65-D208-B20C-9FC7
class BeatingDelay final : public IDelay {
public:
    /// Both must outlive the delay.
    BeatingDelay(IDelay& inner, IAlive& alive) noexcept;

    /// Waits through the inner delay, then beats.
    void waitMs(std::uint32_t ms) override;

private:
    IDelay& inner_;
    IAlive& alive_;
};

}  // namespace radio
