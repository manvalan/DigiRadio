// uses-cert: stamp-file GOLD 9ACB-C7F8-E242-170B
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
// uses-cert: stamp GOLD 8B3E-6239-ACAA-242D
class BluetoothPowerEndpoint final : public ILongEndpoint {
public:
    /// Serves one direction over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 9166-22C2-8F08-1717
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
// uses-cert: stamp GOLD 969F-4A4F-BB06-AE03
class BluetoothScanEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 59A6-C7BB-9C18-43F6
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
// uses-cert: stamp GOLD 9565-CC1A-58FF-B82D
class BluetoothConnectEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 0C69-C2B9-EBB5-3658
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
// uses-cert: stamp GOLD 4605-0878-4D85-466C
class BluetoothReconnectEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 5AC6-B39B-F1CE-0D60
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
