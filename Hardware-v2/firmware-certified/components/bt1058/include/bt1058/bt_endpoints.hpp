// uses-cert: stamp-file GOLD 99B2-9668-9FD7-6D4C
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
// uses-cert: stamp GOLD A56B-58A0-A900-87E6
struct BtStatusSources {
    /// Where the module is.
    const boot::BtStatusCell& status;
    /// The A2DP state and the pairing window.
    const BtLinkStateCell& link;
};

/// Answers GET with the state of the Bluetooth. A query only.
// uses-cert: stamp GOLD 211B-47A6-8316-AB2F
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
// uses-cert: stamp GOLD 225C-3A7D-79C3-4914
struct BtRequestPorts {
    /// Where the request is left for the task of the module.
    BtPairRequestCell& request;
    /// Where the module is: a request is taken only at Ready.
    const boot::BtStatusCell& status;
};

/// Asks on POST to open the pairing window. The body is ignored.
// uses-cert: stamp GOLD 2DB5-73AC-4BAA-AF3F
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
