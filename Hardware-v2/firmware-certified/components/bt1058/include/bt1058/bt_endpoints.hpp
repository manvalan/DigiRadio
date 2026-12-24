// uses-cert: stamp-file GOLD C28F-B2C6-8F05-EA5F
/// @file
/// The two Bluetooth commands as endpoints: bt-status and bt-pair. None takes
/// text for the module, so no AT line can come from a client.
#pragma once

#include "boot/bt_status.hpp"
#include "boot/endpoint.hpp"
#include "boot/http_types.hpp"
#include "bt1058/bt_remote_cells.hpp"

namespace bt1058 {

/// What bt-status reads. Both must outlive the endpoint.
// uses-cert: stamp GOLD A145-2628-67B8-2841
struct BtStatusSources {
    /// Where the module is.
    const boot::BtStatusCell& status;
    /// The A2DP state and the pairing window.
    const BtLinkStateCell& link;
};

/// Answers GET with the state of the Bluetooth. A query only.
// uses-cert: stamp GOLD 82B4-CCC0-A4C5-AD32
class BtStatusEndpoint final : public boot::IEndpoint {
public:
    /// Reads the given cells.
    explicit BtStatusEndpoint(const BtStatusSources& sources) noexcept;

    /// Answers a GET with the state; any other method is not served.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    BtStatusSources sources_;
};

/// What bt-pair works with. Both must outlive the endpoint.
// uses-cert: stamp GOLD 40B2-63C5-DC7D-99CC
struct BtRequestPorts {
    /// Where the request is left for the task of the module.
    BtPairRequestCell& request;
    /// Where the module is: a request is taken only at Ready.
    const boot::BtStatusCell& status;
};

/// Asks on POST to open the pairing window. The body is ignored.
// uses-cert: stamp GOLD 0A93-1CEC-AD68-D8CF
class BtPairEndpoint final : public boot::IEndpoint {
public:
    /// Works with the given cells.
    explicit BtPairEndpoint(const BtRequestPorts& ports) noexcept;

    /// Answers a POST with 202 when the module is Ready; otherwise with 409
    /// and the state, leaving no request. Any other method is not served.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    BtRequestPorts ports_;
};

}  // namespace bt1058
