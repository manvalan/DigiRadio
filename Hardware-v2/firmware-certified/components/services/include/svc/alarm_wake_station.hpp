// uses-cert: stamp-file GOLD C9F7-8898-F785-1055
/// @file
/// Pass 7 of the wake sequence: the station, or the beep.
#pragma once

#include "svc/alarm_wake_ports.hpp"
#include "svc/alarm_wake_step.hpp"
#include "svc/source_control.hpp"
#include "svc/station_store_port.hpp"
#include "svc/tune_target_port.hpp"

namespace svc {

/// What pass 7 acts through. All of it outlives the station.
// uses-cert: stamp GOLD 5864-4DF9-B629-7D28
struct WakeStationPorts {
    /// Selects the radio band, or the beep.
    ISourceSelect& source;
    /// Tunes the station.
    ITuneTarget& tuner;
    /// Says whether the station is still stored.
    const IStationStore& stations;
};

/// Selects the source and tunes the station while nothing holds the sound.
/// A station that is missing, gone or cannot be tuned gives way to the beep.
// uses-cert: stamp GOLD 177B-00C6-C938-DA09
class WakeStation final {
public:
    /// The ports and the sound must outlive this.
    // uses-cert: stamp GOLD 8A64-BD2B-29F6-C843
    WakeStation(const WakeStationPorts& ports,
                const IWakeSound& sound) noexcept
        : ports_(ports), sound_(sound) {}

    /// One round of Source or Tune.
    [[nodiscard]] WakeResult advance(WakePhase phase,
                                     const WakeTurn& turn) const;

private:
    [[nodiscard]] WakeResult select(const WakeTurn& turn) const;
    [[nodiscard]] WakeResult tune(const WakeTurn& turn) const;

    /// Selects the beep in place of the station; step says why.
    [[nodiscard]] WakeResult beep(WakeStep step) const;

    /// Whether any reason holds the sound.
    [[nodiscard]] bool held() const;

    /// Whether a list that was read no longer has the station.
    [[nodiscard]] bool gone(const TuneTarget& target) const;

    WakeStationPorts ports_;
    const IWakeSound& sound_;
};

}  // namespace svc
