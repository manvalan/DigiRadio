// uses-cert: stamp-file GOLD 9531-44C9-3B33-B049
/// @file
/// GET /api/system/version: which image runs and what the radio serves.
#pragma once

#include "api/command_gate.hpp"
#include "api/route_features.hpp"
#include "api/page_source_status.hpp"
#include "api/running_image.hpp"
#include "api/safe_network_status.hpp"
#include "api/site_approval_status.hpp"
#include "api/version_codec.hpp"
#include "api/station_address.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// What an update of the radio waits for.
// uses-cert: stamp GOLD C6AF-FE7D-6C5A-516B
struct UpdateStatusPorts {
    /// What the release site last answered.
    const ISiteApprovalStatus& site;
    /// Whether the safe image has the home network.
    const ISafeNetworkStatus& safeNetwork;
};

/// What the version route reads; everything outlives the endpoint.
// uses-cert: stamp GOLD 48B1-3F0B-6344-69B8
struct VersionPorts {
    /// The running image.
    const IRunningImage& image;
    /// The address of the station.
    const IStationAddress& station;
    /// The command gate.
    const ICommandGate& gate;
    /// The name of the safe access point.
    const ISafeAccessPointName& safeAp;
    /// The trial, read only while the image is on it.
    const ITrialProgress& trial;
    /// The answers an update waits for.
    UpdateStatusPorts update;
    /// The features of the route groups the composition registered.
    const ComposedFeatures& features;
};

/// Read-only. The features are those the composition registered.
// uses-cert: stamp GOLD 957A-4711-4F18-04EE
class VersionEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports. page says where the radio page
    /// comes from; without it the answer says nothing about the page.
    // uses-cert: stamp GOLD 8ABA-DFC3-10C3-7A6E
    explicit VersionEndpoint(
        const VersionPorts& ports,
        const IPageSourceStatus& page = noPageSourceStatus()) noexcept
        : ports_(ports), page_(page)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    /// Everything the answer says, or the failure of the first port.
    [[nodiscard]] std::expected<VersionAnswer, PortFailure> read() const;

    /// Nothing for a confirmed image, without asking the port.
    [[nodiscard]] std::expected<std::optional<TrialProgressView>,
                                PortFailure>
    progressOf(const RunningImageView& image) const;

    VersionPorts ports_;
    const IPageSourceStatus& page_;
};

}  // namespace api
