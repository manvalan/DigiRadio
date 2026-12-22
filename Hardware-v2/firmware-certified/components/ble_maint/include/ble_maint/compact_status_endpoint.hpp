// uses-cert: stamp-file GOLD 0C52-BA5D-22AA-3050
/// @file
/// Endpoint of the BLE status command: the compact status, never the health
/// card, which does not fit in a BLE answer.
#pragma once

#include "boot/bt_status.hpp"
#include "boot/endpoint.hpp"
#include "boot/health_report.hpp"
#include "boot/health_source.hpp"
#include "boot/http_types.hpp"
#include "boot/safe_return_status.hpp"

namespace ble_maint {

/// Answers GET with the compact status rendered from a read-only source.
// uses-cert: stamp GOLD 5E8D-06EC-854A-1345
class CompactStatusEndpoint : public boot::IEndpoint {
public:
    /// Binds the endpoint to the read-only source, to the build identity, to
    /// the status of the Bluetooth module and to the state of the recovery,
    /// both read at every GET; the sources must outlive it.
    CompactStatusEndpoint(const boot::IHealthSource& source,
                          boot::BuildInfo build,
                          const boot::BtStatusCell& bt,
                          const boot::SafeReturnStatusCell& safeReturn);

    /// Answers a GET with the compact status; any other method is not served.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const boot::IHealthSource& source_;
    boot::BuildInfo build_;
    const boot::BtStatusCell& bt_;
    const boot::SafeReturnStatusCell& safeReturn_;
};

}  // namespace ble_maint
