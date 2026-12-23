// uses-cert: stamp-file GOLD 4C2A-D628-4E01-96A1
/// @file
/// Composition of U3.
#include "u3_wiring.hpp"

namespace firmware {

/// The host of U3 is SPI3; the look releases its pads before opening it.
// uses-cert: stamp GOLD 031C-5AC8-1543-00AF
U3Bus::U3Bus() noexcept
    : spi(platform::SpiHostId::ExtFlash), look({spi, pads, yield, clock})
{
}

/// Only a part that the look accepted and found idle is handed over. A
/// hand-over that fails is a read of the ID that failed: no pass stands.
// uses-cert: stamp GOLD 0548-59B2-80B7-0BE9
void U3Side::start(const core::IMonotonicClock& time)
{
    const storage::U3Look& found = bus.look.look();
    watch.booted(found, time.now());
    const auto id = found.probe.id();
    if (found.outcome && id && !flash.attach.attach(*id)) {
        check.onRereadFault(diag::RereadFault::ReadFailed, time.now());
    }
}

// uses-cert: stamp GOLD D493-BA26-4545-5A8E
void U3Side::tick(core::Instant<core::ms> now)
{
    watch.tick(now);
}

}  // namespace firmware
