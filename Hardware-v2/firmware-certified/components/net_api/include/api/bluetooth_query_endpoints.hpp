// uses-cert: stamp-file GOLD 8F68-1E20-35CC-38B5
/// @file
/// GET /api/bluetooth/status and paired. Each asks the state port for cached
/// values and sends nothing to the module.
#pragma once

#include "api/bluetooth_state.hpp"
#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET /api/bluetooth/status.
// uses-cert: stamp GOLD 9DF9-B84F-C7F9-E2DD
class BluetoothStatusEndpoint final : public boot::IEndpoint {
public:
    /// Reads the state, which, with the gate, must outlive the endpoint.
    // uses-cert: stamp GOLD E6B8-80FA-E4B7-A19F
    BluetoothStatusEndpoint(const IBluetoothState& state,
                            const ICommandGate& gate) noexcept
        : state_(state), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const IBluetoothState& state_;
    const ICommandGate& gate_;
};

/// GET /api/bluetooth/paired.
// uses-cert: stamp GOLD 978C-A919-A31D-5991
class PairedDevicesEndpoint final : public boot::IEndpoint {
public:
    /// Reads the state, which, with the gate, must outlive the endpoint.
    // uses-cert: stamp GOLD 5A14-1499-372A-5BBF
    PairedDevicesEndpoint(const IBluetoothState& state,
                          const ICommandGate& gate) noexcept
        : state_(state), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const IBluetoothState& state_;
    const ICommandGate& gate_;
};

}  // namespace api
