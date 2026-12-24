// uses-cert: stamp-file GOLD 94FF-B149-C6A5-F62D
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
// uses-cert: stamp GOLD EC8D-ED02-4D5B-5C30
struct BtHttpEndpoints {
    /// State of the Bluetooth, on GET.
    boot::IEndpoint* status = nullptr;
    /// Opening of the pairing window, on POST.
    boot::IEndpoint* pair = nullptr;
};

/// Serves bt-status and bt-pair on their paths.
// uses-cert: stamp GOLD 6387-AC17-47BE-A8E0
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
