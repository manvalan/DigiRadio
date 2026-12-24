// uses-cert: stamp-file GOLD 99D9-C645-D3CE-EB10
/// @file
/// POST /api/bluetooth/pair, pair/stop, disconnect and auto-reconnect.
#pragma once

#include <cstdint>

#include "api/bluetooth_control.hpp"
#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// A command of the module that takes no body.
enum class BtAction : std::uint8_t { Pair, StopPairing, Disconnect };

/// One of pair, pair/stop and disconnect, answering {"status":"pairing"},
/// "idle" or "ok" (disconnect). The body is not read.
// uses-cert: stamp GOLD 6E16-2B31-D709-E0D2
class BtActionEndpoint final : public boot::IEndpoint {
public:
    /// Serves one action over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 2BDE-5007-A021-FF36
    BtActionEndpoint(IBluetoothControl& port, const ICommandGate& gate,
                     BtAction action) noexcept
        : port_(port), gate_(gate), action_(action)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse run();

    IBluetoothControl& port_;
    const ICommandGate& gate_;
    BtAction action_;
};

/// POST /api/bluetooth/auto-reconnect.
// uses-cert: stamp GOLD 82E5-9C8C-FBCA-6268
class AutoReconnectEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD B85B-4C96-4833-89DA
    AutoReconnectEndpoint(IBluetoothControl& port,
                          const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    IBluetoothControl& port_;
    const ICommandGate& gate_;
};

}  // namespace api
