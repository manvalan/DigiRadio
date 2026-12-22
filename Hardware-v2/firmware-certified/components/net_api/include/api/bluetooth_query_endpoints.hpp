// uses-cert: stamp-file GOLD 1D69-7A15-1CA5-7FF2
/// @file
/// GET /api/bluetooth/status and paired. Each asks the state port for cached
/// values and sends nothing to the module.
#pragma once

#include "api/bluetooth_state.hpp"
#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET /api/bluetooth/status.
// uses-cert: stamp GOLD D2C0-1C54-00FE-A30C
class BluetoothStatusEndpoint final : public boot::IEndpoint {
public:
    /// Reads the state, which, with the gate, must outlive the endpoint.
    // uses-cert: stamp GOLD E20D-D830-37E2-24D1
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
// uses-cert: stamp GOLD 1426-CD7D-25B4-97E7
class PairedDevicesEndpoint final : public boot::IEndpoint {
public:
    /// Reads the state, which, with the gate, must outlive the endpoint.
    // uses-cert: stamp GOLD C7A7-C05A-A8D1-EFC8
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
