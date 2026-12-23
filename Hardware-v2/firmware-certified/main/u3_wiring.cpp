// uses-cert: stamp-file GOLD 43A1-E345-0EEF-AF90
/// @file
/// Composition of U3 without a filesystem and of the services loop.
#include "u3_wiring.hpp"

#include <cstddef>

#include "boot/periodic_constants.hpp"

namespace firmware {

namespace {

/// The list of the steps written in place. It cannot be refused: the count
/// is checked when compiled and each entry is the address of an object.
template <std::size_t N>
// uses-cert: stamp GOLD 62D0-8108-9CF1-3A25
boot::PeriodicList stepList(core::IPeriodic* const (&steps)[N])
{
    static_assert(N <= boot::kMaxPeriodicJobs, "too many service steps");
    return *boot::PeriodicList::make(steps);
}

}  // namespace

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

/// U3 comes last: its read never delays the power side.
// uses-cert: stamp GOLD B996-3564-1071-9C92
ServicesLoop::ServicesLoop(core::IPeriodic& power,
                           core::IPeriodic& audio) noexcept
    : work(stepList({&power, &audio, &u3}))
{
}

}  // namespace firmware
