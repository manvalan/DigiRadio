// uses-cert: stamp-file GOLD 38F7-5415-EFF9-8576
/// @file
/// Change of the audio source, silent and only with the analog supply on.
#pragma once

#include <cstdint>
#include <expected>
#include <mutex>

#include "core/power_epoch.hpp"
#include "svc/audio_source.hpp"
#include "svc/output_gate.hpp"
#include "svc/route_keeper.hpp"
#include "svc/source_control.hpp"
#include "svc/source_hold.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// Keeps the current source and changes it through the ports. Any task may
/// call it: what changes the sound takes the mutex, what reads the source
/// does not wait.
// uses-cert: stamp GOLD 0D0C-2480-7C4C-9409
class SourceSelector final : public ISourceSelect,
                             public IStandby,
                             public ISourceHold {
public:
    /// Nothing is routed until sync or select. The ports must outlive this.
    SourceSelector(SourcePorts ports, AudioSource initial);

    /// Changes the source; refuses a source that cannot be listened to, and
    /// any change while the analog supply is off.
    [[nodiscard]] std::expected<void, SourceError> select(
        AudioSource source) override;

    /// Brings the DSP in line with the chosen source; does nothing while the
    /// analog supply is off.
    [[nodiscard]] std::expected<void, SourceError> sync();

    /// Writes volume and source again, as to a DSP just powered; the
    /// start-up volume is set before the source is routed.
    [[nodiscard]] std::expected<void, SourceError> reapply();

    /// Shuts the output until leave; refuses while the analog supply is off.
    [[nodiscard]] std::expected<void, SourceError> enter() override;

    /// Reopens the output, routing first if something is left to write.
    [[nodiscard]] std::expected<void, SourceError> leave() override;

    /// Holds the mutex, so that no change runs while the result lives.
    [[nodiscard]] SourceHold hold() override;

    /// The chosen source.
    [[nodiscard]] AudioSource current() const noexcept override;

    /// The radio band last selected, FM before any.
    [[nodiscard]] AudioSource lastRadio() const noexcept override;

private:
    /// Forgets route and standby when the supply was switched on again.
    void refreshPower();

    /// The policy around: start-up volume if due, route, profile.
    [[nodiscard]] std::expected<void, SourceError> switchTo(
        AudioSource target);

    /// Gives up a change whose mute failed.
    [[nodiscard]] std::expected<void, SourceError> abortSwitch();

    SourcePorts ports_;
    OutputGate gate_;
    RouteKeeper keeper_;
    core::PowerEpoch powerEpoch_{core::PowerEpoch::first()};
    std::mutex mutex_;
};

}  // namespace svc
