// uses-cert: stamp-file GOLD FF9D-DE5F-D5C8-E7F2
/// @file
/// Composition of U3: its pads, its transport and its watch.
#include "u3_wiring.hpp"

#include "wiring.hpp"

namespace firmware {

/// The yield and the heartbeat are built before the transport that uses
/// them.
// uses-cert: stamp GOLD BFD2-3D6B-8608-548F
U3Transport::U3Transport(storage::IU3ReadPins& pins, Link& link) noexcept
    : heart(link.monitor, link.clock),
      io(storage_shell::BitBangFlashParts{.pins = pins, .lock = lock,
                                          .heartbeat = heart, .yield = yield,
                                          .clock = link.clock})
{
}

/// Nothing here talks to U3.
// uses-cert: stamp GOLD B396-5DC5-9614-AE0B
U3Side::U3Side(Link& link) noexcept : transport(pins, link) {}

/// The look runs before any other task, so it needs no lock.
// uses-cert: stamp GOLD E9D0-CC1B-16E3-D107
void U3Side::start(const core::IMonotonicClock& time)
{
    found = reader.look();
    watch.booted(*found, time.now());
}

// uses-cert: stamp GOLD 41EF-1F3E-C7FE-6FD8
void U3Side::tick(core::Instant<core::ms> now)
{
    watch.tick(now);
}

}  // namespace firmware
