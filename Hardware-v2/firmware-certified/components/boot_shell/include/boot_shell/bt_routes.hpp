// uses-cert: stamp-file GOLD 3DA7-7933-4724-0BAD
/// @file
/// The two HTTP routes of the Bluetooth commands.
#pragma once

#include "boot/endpoint.hpp"
#include "boot/unserved_endpoint.hpp"
#include "boot_shell/endpoint_route.hpp"
#include "boot_shell/esp_http_api.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// The endpoints of the Bluetooth commands. A build that does not compose the
/// Bluetooth leaves them null, and their routes serve nothing.
// uses-cert: stamp GOLD 900F-7CC3-E770-6C2B
struct BtHttpEndpoints {
    /// State of the Bluetooth, on GET.
    boot::IEndpoint* status = nullptr;
    /// Opening of the pairing window, on POST.
    boot::IEndpoint* pair = nullptr;
};

/// Serves bt-status and bt-pair on their paths.
// uses-cert: stamp GOLD CABA-7B63-2C07-F2AA
class BtRoutes {
public:
    /// Serves the endpoints that are not null; they must outlive the routes.
    explicit BtRoutes(const BtHttpEndpoints& endpoints);

    /// Registers both routes on the server.
    [[nodiscard]] EspResult<void> registerOn(IEspHttpApi& http);

    /// True once one of the routes has answered a request.
    [[nodiscard]] bool served() const noexcept;

private:
    boot::UnservedEndpoint unserved_;
    EndpointRoute status_;
    EndpointRoute pair_;
};

}  // namespace boot_shell
