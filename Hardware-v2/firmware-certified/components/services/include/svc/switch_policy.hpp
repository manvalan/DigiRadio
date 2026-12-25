// uses-cert: stamp-file GOLD EAE5-51CB-7193-EDA2
/// @file
/// How the output is treated around a change of source.
#pragma once

#include <expected>

#include "svc/output_gate.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// What the selector does to the output before and after a new route. It
/// gets the gate of the selector, the one owner of the mute.
// uses-cert: stamp GOLD 8FAB-D8CA-3B21-FF01
class ISwitchPolicy {
public:
    /// Lets the concrete policy release its resources.
    virtual ~ISwitchPolicy() = default;

    /// Prepares the output for a new route; on a failure the change is
    /// given up.
    [[nodiscard]] virtual std::expected<void, SourceError> before(
        OutputGate& gate) = 0;

    /// Brings the output back once the route has been tried.
    [[nodiscard]] virtual std::expected<void, SourceError> after(
        OutputGate& gate) = 0;
};

/// Program v5: the route changes under the mute, after it has settled.
// uses-cert: stamp GOLD 323B-C097-1FFF-6A96
class MuteAround final : public ISwitchPolicy {
public:
    /// The wait must outlive this.
    // uses-cert: stamp GOLD 6DC7-0A3C-DA02-8E85
    explicit MuteAround(IWait& wait) : wait_(wait) {}

    /// Mutes and lets the mute settle.
    [[nodiscard]] std::expected<void, SourceError> before(
        OutputGate& gate) override;

    /// Unmutes, unless in standby.
    [[nodiscard]] std::expected<void, SourceError> after(
        OutputGate& gate) override;

private:
    IWait& wait_;
};

/// Program v6: the DSP crosses the input volumes inside the route, so a
/// change leaves the program mute alone.
// uses-cert: stamp GOLD 4253-D013-18FD-FB19
class Crossfade final : public ISwitchPolicy {
public:
    /// Does nothing: nothing is muted nor waited for.
    [[nodiscard]] std::expected<void, SourceError> before(
        OutputGate& gate) override;

    /// Unmutes only an output that standby or a failure left muted.
    [[nodiscard]] std::expected<void, SourceError> after(
        OutputGate& gate) override;
};

}  // namespace svc
