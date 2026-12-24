// uses-cert: stamp-file GOLD 8FC2-DF56-CFED-CC47
/// @file
/// Routes of the Bluetooth commands.

#include "boot_shell/bt_routes.hpp"

#include "boot/http_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 99ED-E23A-8448-084A
BtRoutes::BtRoutes(const BtHttpEndpoints& endpoints)
    : status_(endpoints.status != nullptr ? *endpoints.status : unserved_,
              boot::HttpMethod::Get, boot::kBtStatusPath),
      pair_(endpoints.pair != nullptr ? *endpoints.pair : unserved_,
            boot::HttpMethod::Post, boot::kBtPairPath)
{
}

// uses-cert: stamp GOLD 0DC5-DCE6-05AE-F2A9
EspResult<void> BtRoutes::registerOn(IEspHttpApi& http)
{
    return http
        .registerRoute(boot::kBtStatusPath, boot::HttpMethod::Get, status_)
        .and_then([this, &http] {
            return http.registerRoute(boot::kBtPairPath,
                                      boot::HttpMethod::Post, pair_);
        });
}

// uses-cert: stamp GOLD DC76-A7B6-9287-A6D2
bool BtRoutes::served() const noexcept
{
    return status_.served() || pair_.served();
}

}  // namespace boot_shell
