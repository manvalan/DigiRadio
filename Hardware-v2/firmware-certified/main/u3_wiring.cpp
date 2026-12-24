// uses-cert: stamp-file GOLD 559C-A0D8-DE33-32BE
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

// uses-cert: stamp GOLD 9971-5623-09CD-2DE6
void U3Side::start(const core::IMonotonicClock& time)
{
    watch.booted(reader.look(), time.now());
}

// uses-cert: stamp GOLD 8FD9-6CA0-2B53-1114
void U3Side::tick(core::Instant<core::ms> now)
{
    watch.tick(now);
}

/// U3 comes last: its read never delays the power side.
// uses-cert: stamp GOLD 4898-A6B8-5385-E7AC
ServicesLoop::ServicesLoop(core::IPeriodic& power, core::IPeriodic& audio,
                           const ListenSideParts& listen,
                           const SleepSources& timer) noexcept
    : listening(listen),
      sleep(timer, listening),
      work(stepList({&power, &audio, &listening.starter, &sleep.paced,
                     &listening.quiet, &listening.keeper, &u3}))
{
}

}  // namespace firmware
