// uses-cert: stamp-file GOLD EC09-C08A-2B77-AF3B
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
// uses-cert: stamp GOLD 8346-CB69-4BDE-EA7B
boot::PeriodicList stepList(core::IPeriodic* const (&steps)[N])
{
    static_assert(N <= boot::kMaxPeriodicJobs, "too many service steps");
    return *boot::PeriodicList::make(steps);
}

}  // namespace

// uses-cert: stamp GOLD 34D0-66B3-F762-E677
void U3Side::start(const core::IMonotonicClock& time)
{
    watch.booted(reader.look(), time.now());
}

// uses-cert: stamp GOLD CACF-BFFA-A9C1-05FA
void U3Side::tick(core::Instant<core::ms> now)
{
    watch.tick(now);
}

/// U3 comes last: its read never delays the power side.
// uses-cert: stamp GOLD AA8E-E0F3-1FE4-7003
ServicesLoop::ServicesLoop(core::IPeriodic& power, core::IPeriodic& audio,
                           const ListenSideParts& listen) noexcept
    : listening(listen),
      work(stepList({&power, &audio, &listening.starter, &u3}))
{
}

}  // namespace firmware
