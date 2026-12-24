// uses-cert: stamp-file GOLD 7A3F-3E31-4A11-2698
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
// uses-cert: stamp GOLD 9A5D-B630-C076-A4E3
class BeatingDelay final : public IDelay {
public:
    /// Both must outlive the delay.
    BeatingDelay(IDelay& inner, IAlive& alive) noexcept;

    /// Waits through the inner delay, then beats.
    void wait(core::Delay<core::ms> duration) override;

private:
    IDelay& inner_;
    IAlive& alive_;
};

}  // namespace radio
