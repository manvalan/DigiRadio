// uses-cert: stamp-file GOLD 842B-FA6E-A772-218C
/// @file
/// The Wi-Fi routes: provisioning, reset and scan.
#pragma once

#include <optional>

#include "api/command_gate.hpp"
#include "api/long_endpoint.hpp"
#include "api/wifi_scan.hpp"
#include "api/wifi_setup.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// POST /api/wifi: stores the credentials and answers
/// {"status":"saved","reboot_in_sec":0}. The radio does not restart: the
/// owner of the port joins the new network.
// uses-cert: stamp GOLD 6AB8-F858-5293-7B0A
class WifiProvisionEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports, which must outlive the endpoint.
    // uses-cert: stamp GOLD F470-881A-589A-8779
    WifiProvisionEndpoint(IWifiSetup& port, const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request. The passphrase appears in no answer.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse storeAndAnswer(
        const boot::WifiCredentials& credentials);

    IWifiSetup& port_;
    const ICommandGate& gate_;
};

/// POST /api/wifi/reset: forgets the credentials and answers
/// {"status":"reset","reboot_in_sec":0}, without a restart. The body is not
/// read.
// uses-cert: stamp GOLD 1536-0EDE-5E44-D450
class WifiResetEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports, which must outlive the endpoint.
    // uses-cert: stamp GOLD 60AF-98AA-C46B-0E0F
    WifiResetEndpoint(IWifiSetup& port, const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    IWifiSetup& port_;
    const ICommandGate& gate_;
};

/// POST /api/wifi/scan, a long route. A failed scan is 500 scan_failed, a
/// busy one 409 busy.
// uses-cert: stamp GOLD B981-2B64-7051-688A
class WifiScanEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD AE25-194C-884D-FC2B
    WifiScanEndpoint(IWifiScan& port, const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// 404 to another method, 403 to a refused command.
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& request) const override;

    /// Scans within kWifiScanDeadline and answers the networks.
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest& request) override;

private:
    IWifiScan& port_;
    const ICommandGate& gate_;
};

}  // namespace api
