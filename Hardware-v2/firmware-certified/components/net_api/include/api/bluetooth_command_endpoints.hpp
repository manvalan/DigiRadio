// uses-cert: stamp-file GOLD 1330-4948-1603-D2E9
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
// uses-cert: stamp GOLD CEF0-C4EC-8B55-FD98
class BtActionEndpoint final : public boot::IEndpoint {
public:
    /// Serves one action over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 61D9-C463-5DC9-A021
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
// uses-cert: stamp GOLD 25EA-8C0C-6C3A-9E01
class AutoReconnectEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD E5B2-DD0A-183E-B733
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
