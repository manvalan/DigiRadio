// uses-cert: stamp-file GOLD BAD2-9206-F606-0C62
/// @file
/// Routes of the Bluetooth commands.

#include "boot_shell/bt_routes.hpp"

#include "boot/http_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 6FF4-61B2-211D-ECF9
BtRoutes::BtRoutes(const BtHttpEndpoints& endpoints)
    : status_(endpoints.status != nullptr ? *endpoints.status : unserved_,
              boot::HttpMethod::Get, boot::kBtStatusPath),
      pair_(endpoints.pair != nullptr ? *endpoints.pair : unserved_,
            boot::HttpMethod::Post, boot::kBtPairPath)
{
}

// uses-cert: stamp GOLD 7321-D28F-69EB-3B14
EspResult<void> BtRoutes::registerOn(IEspHttpApi& http)
{
    return http
        .registerRoute(boot::kBtStatusPath, boot::HttpMethod::Get, status_)
        .and_then([this, &http] {
            return http.registerRoute(boot::kBtPairPath,
                                      boot::HttpMethod::Post, pair_);
        });
}

// uses-cert: stamp GOLD AB1E-4966-1B22-4C88
bool BtRoutes::served() const noexcept
{
    return status_.served() || pair_.served();
}

}  // namespace boot_shell
