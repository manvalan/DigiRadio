// uses-cert: stamp-file GOLD C4F0-0CE0-B8EC-466C
/// @file
/// Endpoint of the BLE status command: the compact status, never the health
/// card, which does not fit in a BLE answer.
#pragma once

#include "boot/bt_status.hpp"
#include "boot/endpoint.hpp"
#include "boot/health_report.hpp"
#include "boot/health_source.hpp"
#include "boot/http_types.hpp"

namespace ble_maint {

/// Answers GET with the compact status rendered from a read-only source.
// uses-cert: stamp GOLD 6BB5-79E8-C69C-DD97
class CompactStatusEndpoint : public boot::IEndpoint {
public:
    /// Binds the endpoint to the read-only source, to the build identity and
    /// to the status of the Bluetooth module, read at every GET.
    CompactStatusEndpoint(const boot::IHealthSource& source,
                          boot::BuildInfo build,
                          const boot::BtStatusCell& bt);

    /// Answers a GET with the compact status; any other method is not served.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const boot::IHealthSource& source_;
    boot::BuildInfo build_;
    const boot::BtStatusCell& bt_;
};

}  // namespace ble_maint
