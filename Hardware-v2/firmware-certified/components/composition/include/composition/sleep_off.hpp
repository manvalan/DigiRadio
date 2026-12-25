// uses-cert: stamp-file GOLD 7B96-D751-EF0F-11C1
/// @file
/// The end of the sleep timer: the ordered switch-off of a person.
#pragma once

#include "composition/listen_starter.hpp"
#include "composition/quiet_sequence.hpp"
#include "svc/sleep_end.hpp"

namespace composition {

/// What the end of a sleep acts through. All of it outlives the adapter.
// uses-cert: stamp GOLD 7FB5-AADB-B4C2-DFE3
struct SleepOffPorts {
    /// Forgets the switch-on still settling.
    ListenStarter& starter;
    /// Mutes, then switches off.
    QuietSequence& quiet;
};

/// Stops the radio as the listener who set the timer asked: the preference
/// goes to Off, so it stays off after a restart.
// uses-cert: stamp GOLD 904D-AD95-B072-24BF
class SleepOff final : public svc::ISleepEnd {
public:
    /// Takes the ports; touches nothing.
    explicit SleepOff(const SleepOffPorts& ports) noexcept;

    /// Begins the switch-off with the cause Sleep.
    void sleepEnded(core::Instant<core::ms> now) override;

private:
    SleepOffPorts ports_;
};

}  // namespace composition
