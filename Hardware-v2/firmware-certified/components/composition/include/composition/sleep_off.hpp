// uses-cert: stamp-file GOLD D4B3-30A9-83B3-B8A9
/// @file
/// The end of the sleep timer: the ordered switch-off of a person.
#pragma once

#include "composition/listen_starter.hpp"
#include "composition/quiet_sequence.hpp"
#include "svc/sleep_end.hpp"

namespace composition {

/// What the end of a sleep acts through. All of it outlives the adapter.
// uses-cert: stamp GOLD 5ED9-817C-79EC-1994
struct SleepOffPorts {
    /// Forgets the switch-on still settling.
    ListenStarter& starter;
    /// Mutes, then switches off.
    QuietSequence& quiet;
};

/// Stops the radio as the listener who set the timer asked: the preference
/// goes to Off, so it stays off after a restart.
// uses-cert: stamp GOLD 53D3-4BE5-A4AC-AEA5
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
