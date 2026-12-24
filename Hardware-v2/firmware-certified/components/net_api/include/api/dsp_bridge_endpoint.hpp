// uses-cert: stamp-file GOLD DD96-CDCB-8894-0D3B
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
// uses-cert: stamp GOLD 6D89-4D2A-7828-CA20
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
// uses-cert: stamp GOLD 8D93-7071-5A19-D276
class DspBridgeEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one direction over the ports.
    // uses-cert: stamp GOLD BEBC-2A75-AA66-2E90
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
