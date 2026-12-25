// uses-cert: stamp-file GOLD 4A5B-FE9F-D507-A51B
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

}  // namespace svc
