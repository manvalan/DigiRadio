// uses-cert: stamp-file GOLD 470F-E0EA-F437-5074
/// @file
/// The service port of the SigmaStudio+ bridge, for the command layer.
#pragma once

#include <expected>

#include "dsp/bridge_types.hpp"
#include "platform/explicit_command.hpp"

namespace dsp {

/// What the app may ask of the bridge. The command layer calls it: the
/// approved commands are BridgeOpen (BridgeScope::Parameters) and
/// BridgeOpenProgram (BridgeScope::Program), HTTP POST only, without a
/// password. The command fixes the scope; the body only names the peer,
/// read with parseIpv4(). Nothing here opens on its own, at boot or from
/// stored settings.
// uses-cert: stamp GOLD 73D9-477B-BA86-C6DF
class ISigmaBridge {
public:
    /// Lets the concrete service release its resources.
    virtual ~ISigmaBridge() = default;

    /// Opens for one peer and scope, closing by itself after kBridgeIdle
    /// without an admitted request. AlreadyOpen, AnalogOff, UpdateRunning,
    /// U14Busy or NoMemory leave all as it was.
    virtual std::expected<void, BridgeError> open(
        const platform::ExplicitCommand& command,
        const BridgeOpenRequest& request) = 0;

    /// Closes on a person's command; closed already is no error.
    virtual void close(const platform::ExplicitCommand& command) = 0;

    /// The bridge now.
    [[nodiscard]] virtual BridgeStatusView status() const = 0;
};

}  // namespace dsp
