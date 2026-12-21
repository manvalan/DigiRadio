// uses-cert: stamp-file GOLD D009-9A27-E49B-A15A
/// @file
/// Change of the audio source, silent and only with the analog supply on.
#pragma once

#include <cstdint>
#include <expected>

#include "svc/audio_source.hpp"
#include "svc/output_gate.hpp"
#include "svc/route_keeper.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// Keeps the current source and changes it through the ports.
// uses-cert: stamp GOLD 703B-8FC3-80B1-DFD1
class SourceSelector {
public:
    /// Nothing is routed until sync or select. The ports must outlive this.
    SourceSelector(SourcePorts ports, AudioSource initial);

    /// Changes the source; refuses a source that cannot be listened to, and
    /// any change while the analog supply is off.
    [[nodiscard]] std::expected<void, SourceError> select(AudioSource source);

    /// Brings the DSP in line with the chosen source; does nothing while the
    /// analog supply is off.
    [[nodiscard]] std::expected<void, SourceError> sync();

    /// Writes volume and source again, as to a DSP just powered; the
    /// start-up volume is set before the unmute.
    [[nodiscard]] std::expected<void, SourceError> reapply();

    /// The chosen source.
    [[nodiscard]] AudioSource current() const noexcept;

    /// The radio band last selected, FM before any.
    [[nodiscard]] AudioSource lastRadio() const noexcept;

private:
    /// Forgets the route when the supply was switched on again.
    void refreshPower();

    /// Mute, one wait, start-up volume if due, route, unmute.
    [[nodiscard]] std::expected<void, SourceError> switchTo(
        AudioSource target);

    /// Gives up a change whose mute failed.
    [[nodiscard]] std::expected<void, SourceError> abortSwitch();

    /// Sets the start-up volume of a DSP just powered.
    [[nodiscard]] std::expected<void, SourceError> applyDueVolume();

    SourcePorts ports_;
    OutputGate gate_;
    RouteKeeper keeper_;
    std::uint32_t powerCycle_{0};
};

}  // namespace svc
