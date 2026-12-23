// uses-cert: stamp-file GOLD 5409-EE31-62E2-23C3
/// @file
/// /api/bluetooth/a2dp-codec (GET, POST) and speaker (GET, POST, DELETE).
/// A GET reads cached values and changes nothing.
#pragma once

#include "api/bluetooth_control.hpp"
#include "api/bluetooth_speaker_store.hpp"
#include "api/bluetooth_state.hpp"
#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET the negotiated codec and POST the codecs admitted.
// uses-cert: stamp GOLD 5302-91F4-1C51-EF3F
class A2dpCodecEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports, which must outlive the endpoint.
    // uses-cert: stamp GOLD 8BCD-B37A-72DF-2D2D
    A2dpCodecEndpoint(const IBluetoothState& state, IBluetoothControl& port,
                      const ICommandGate& gate) noexcept
        : state_(state), port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse show(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse admit(const boot::HttpRequest& request);

    const IBluetoothState& state_;
    IBluetoothControl& port_;
    const ICommandGate& gate_;
};

/// GET, POST and DELETE of the saved speaker; it works with the module off.
// uses-cert: stamp GOLD 4B87-417B-AEEF-9119
class SavedSpeakerEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the store, which must outlive the endpoint.
    // uses-cert: stamp GOLD C71C-0452-FA56-EE97
    SavedSpeakerEndpoint(IBluetoothSpeakerStore& store,
                         const ICommandGate& gate) noexcept
        : store_(store), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse show(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse keep(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse forget(
        const boot::HttpRequest& request);

    IBluetoothSpeakerStore& store_;
    const ICommandGate& gate_;
};

}  // namespace api
