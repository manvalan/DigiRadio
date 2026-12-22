// uses-cert: stamp-file GOLD 3091-6022-57F2-8985
/// @file
/// POST /api/dsp/bridge/on and off: the SigmaStudio+ bridge, opened only by
/// a person's command and only to the parameters.
#pragma once

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "commands/command_dispatcher.hpp"
#include "dsp/sigma_bridge.hpp"

namespace api {

/// What a bridge route asks.
enum class BridgeSwitch {
    /// Open for one peer.
    On,
    /// Close.
    Off,
};

/// What the bridge routes use; everything outlives the endpoints.
// uses-cert: stamp GOLD 0CB3-7197-CA4A-1584
struct DspBridgePorts {
    /// The command layer.
    const commands::CommandDispatcher& dispatcher;
    /// The bridge service of the DSP.
    dsp::ISigmaBridge& bridge;
    /// The command gate.
    const ICommandGate& gate;
};

/// The body of on is {"peer":"<IPv4>"}; off reads none. Success answers
/// {"status":"on"} or "off". The bridge refuses with 503 analog_off or
/// no_memory, 409 ota_in_progress, already_open or busy.
// uses-cert: stamp GOLD 408D-5B47-C9C3-D5EA
class DspBridgeEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one direction over the ports.
    // uses-cert: stamp GOLD 5767-C94A-5304-BD89
    DspBridgeEndpoint(const DspBridgePorts& ports,
                      BridgeSwitch wanted) noexcept
        : ports_(ports), wanted_(wanted)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse open(
        const platform::ExplicitCommand& command,
        const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse close(
        const platform::ExplicitCommand& command);

    DspBridgePorts ports_;
    BridgeSwitch wanted_;
};

}  // namespace api
