// uses-cert: stamp-file GOLD 1736-6142-1BF1-2438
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
#include "boot/original_image.hpp"
#include "boot/slot_states.hpp"

namespace api {

/// What an update of the radio waits for.
// uses-cert: stamp GOLD CBC8-EA0F-3DA7-0EE1
struct UpdateStatusPorts {
    /// What the release site last answered.
    const ISiteApprovalStatus& site;
    /// Whether the safe image has the home network.
    const ISafeNetworkStatus& safeNetwork;
};

/// What is read about the images of the flash.
// uses-cert: stamp GOLD 8DCD-9295-9265-B767
struct ImagePorts {
    /// The running image.
    const IRunningImage& running;
    /// The states of the slots and the boot slot.
    const boot::ISlotStates& slots;
    /// The original image, as far as it has been found.
    const boot::IOriginalImage& original;
};

/// What the version route reads; everything outlives the endpoint.
// uses-cert: stamp GOLD F30A-B2C0-7C72-D1F0
struct VersionPorts {
    /// The images of the flash.
    ImagePorts images;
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
// uses-cert: stamp GOLD 6526-D099-B0CE-F384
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

    /// The slots; a read that fails is null in the answer, not a failure.
    [[nodiscard]] SlotsView slotsView() const;

    VersionPorts ports_;
};

}  // namespace api
