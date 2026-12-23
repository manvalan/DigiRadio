// uses-cert: stamp-file GOLD CA8A-369B-C547-77F3
/// @file
/// GET /api/system/version: which image runs and what the radio serves.
#pragma once

#include "api/command_gate.hpp"
#include "api/route_features.hpp"
#include "api/running_image.hpp"
#include "api/safe_network_status.hpp"
#include "api/site_approval_status.hpp"
#include "api/version_codec.hpp"
#include "api/station_address.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// What an update of the radio waits for.
// uses-cert: stamp GOLD CBC8-EA0F-3DA7-0EE1
struct UpdateStatusPorts {
    /// What the release site last answered.
    const ISiteApprovalStatus& site;
    /// Whether the safe image has the home network.
    const ISafeNetworkStatus& safeNetwork;
};

/// What the version route reads; everything outlives the endpoint.
// uses-cert: stamp GOLD 5462-78E3-A5DB-BA14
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
// uses-cert: stamp GOLD 17EE-F1B3-F882-8931
class VersionEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports.
    // uses-cert: stamp GOLD 1375-E9FA-0FDE-3CCD
    explicit VersionEndpoint(const VersionPorts& ports) noexcept
        : ports_(ports)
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
};

}  // namespace api
