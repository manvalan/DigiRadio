// uses-cert: stamp-file GOLD B276-D22C-B5AA-F396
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
// uses-cert: stamp GOLD C38A-13EC-FA8F-24EB
class WifiProvisionEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports, which must outlive the endpoint.
    // uses-cert: stamp GOLD 2CDB-6294-2665-8942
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
// uses-cert: stamp GOLD C376-4195-A1E3-21CF
class WifiResetEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports, which must outlive the endpoint.
    // uses-cert: stamp GOLD C5BB-8393-45D1-DBFC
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
// uses-cert: stamp GOLD 5BFE-71EA-CE6B-1653
class WifiScanEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD E933-5BBE-2E38-0E6C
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
