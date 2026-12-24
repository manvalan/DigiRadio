// uses-cert: stamp-file GOLD F024-A9EC-E285-E3F2
/// @file
/// POST /api/bluetooth/enable, disable, scan, connect and reconnect: long
/// routes, completed by the long worker.
#pragma once

#include <expected>
#include <optional>

#include "api/bluetooth_control.hpp"
#include "api/bluetooth_discovery.hpp"
#include "api/command_gate.hpp"
#include "api/long_endpoint.hpp"

namespace api {

/// POST enable or disable, answering {"status":"enabled"} or "disabled".
/// The body is not read.
// uses-cert: stamp GOLD 8C2C-AAEF-8BDD-1DF6
class BluetoothPowerEndpoint final : public ILongEndpoint {
public:
    /// Serves one direction over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 7AC2-673C-ABFF-9357
    BluetoothPowerEndpoint(IBluetoothControl& port, const ICommandGate& gate,
                           BtPower target) noexcept
        : port_(port), gate_(gate), target_(target)
    {
    }

    /// 404 to another method, 403 to a refused command.
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& request) const override;

    /// Switches the module within kBtPowerDeadline.
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest& request) override;

private:
    IBluetoothControl& port_;
    const ICommandGate& gate_;
    BtPower target_;
};

/// POST scan: {"seconds":1..255}, 45 by default.
// uses-cert: stamp GOLD B185-7518-7A4C-D47C
class BluetoothScanEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD D476-6453-7343-8A4B
    BluetoothScanEndpoint(IBluetoothDiscovery& port,
                          const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// 404, 403, or 400 to an unreadable body.
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& request) const override;

    /// Scans within the seconds asked and kBtScanMargin.
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] std::expected<BtScanDuration, boot::HttpResponse>
    durationOf(const boot::HttpRequest& request) const;

    IBluetoothDiscovery& port_;
    const ICommandGate& gate_;
};

/// POST connect: {"mac":…,"name":…,"save":…}.
// uses-cert: stamp GOLD D5D5-53A1-72FF-FACE
class BluetoothConnectEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 75E6-0BFB-4C8E-9C24
    BluetoothConnectEndpoint(IBluetoothDiscovery& port,
                             const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// 404, 403, or 400 to a refused body.
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& request) const override;

    /// Connects within kBtConnectDeadline.
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] std::expected<BtConnectRequest, boot::HttpResponse>
    speakerOf(const boot::HttpRequest& request) const;

    IBluetoothDiscovery& port_;
    const ICommandGate& gate_;
};

/// POST reconnect: connects the saved speaker. The body is not read.
// uses-cert: stamp GOLD 19C8-7332-4C1C-328C
class BluetoothReconnectEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 3F73-4424-0098-574D
    BluetoothReconnectEndpoint(IBluetoothDiscovery& port,
                               const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// 404 to another method, 403 to a refused command.
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& request) const override;

    /// Reconnects within kBtConnectDeadline.
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest& request) override;

private:
    IBluetoothDiscovery& port_;
    const ICommandGate& gate_;
};

}  // namespace api
