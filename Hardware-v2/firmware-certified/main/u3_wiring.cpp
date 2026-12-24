// uses-cert: stamp-file GOLD 674A-001C-9E50-EAFB
/// @file
/// Composition of U3: its pads, its transport and its watch.
#include "u3_wiring.hpp"

#include "wiring.hpp"

namespace firmware {

/// The yield and the heartbeat are built before the transport that uses
/// them.
// uses-cert: stamp GOLD 36D4-FC53-DEDC-9B2F
U3Transport::U3Transport(storage::IU3ReadPins& pins, Link& link) noexcept
    : heart(link.monitor, link.clock),
      io(storage_shell::BitBangFlashParts{.pins = pins, .lock = lock,
                                          .heartbeat = heart, .yield = yield,
                                          .clock = link.clock})
{
}

/// Nothing here talks to U3.
// uses-cert: stamp GOLD 71EA-85EB-1388-46BF
U3Side::U3Side(Link& link) noexcept : transport(pins, link) {}

/// The look runs before any other task, so it needs no lock.
// uses-cert: stamp GOLD F6FA-B621-F2AA-63CC
void U3Side::start(const core::IMonotonicClock& time)
{
    found = reader.look();
    watch.booted(*found, time.now());
}

// uses-cert: stamp GOLD D673-AF6A-D303-71FD
void U3Side::tick(core::Instant<core::ms> now)
{
    watch.tick(now);
}

}  // namespace firmware
