// uses-cert: stamp-file GOLD D4A4-6813-01F2-4EB0
/// @file
/// GET /api/system/version: which image runs and what the radio serves.
#pragma once

#include "api/command_gate.hpp"
#include "api/running_image.hpp"
#include "api/site_approval_status.hpp"
#include "api/version_codec.hpp"
#include "api/station_address.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// What the version route reads; everything outlives the endpoint.
// uses-cert: stamp GOLD ECA4-4EBB-CAAF-1970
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
    /// What the release site last answered.
    const ISiteApprovalStatus& site;
};

/// Read-only. The features are those of the route tables the server
/// registers.
// uses-cert: stamp GOLD 7F9B-B519-3C57-DDFD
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
