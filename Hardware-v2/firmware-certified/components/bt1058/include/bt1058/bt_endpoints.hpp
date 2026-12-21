// uses-cert: stamp-file GOLD 17D3-E143-67AC-B4A0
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

/// Asks on POST to open the pairing window. The body is ignored.
// uses-cert: stamp GOLD 1348-3669-88EE-97BD
class BtPairEndpoint final : public boot::IEndpoint {
public:
    /// Leaves the request in the cell, which must outlive the endpoint.
    explicit BtPairEndpoint(BtPairRequestCell& request) noexcept;

    /// Answers a POST with 202; any other method is not served.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    BtPairRequestCell& request_;
};

}  // namespace bt1058
