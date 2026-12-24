// uses-cert: stamp-file GOLD 1773-6E18-985B-1DBC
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
// uses-cert: stamp GOLD 0FAD-CDA6-DF8D-6B23
class A2dpCodecEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports, which must outlive the endpoint.
    // uses-cert: stamp GOLD D1E5-5E9B-8696-668A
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
// uses-cert: stamp GOLD 9E39-9F09-5139-E678
class SavedSpeakerEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the store, which must outlive the endpoint.
    // uses-cert: stamp GOLD 2916-73F0-3E21-E578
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
