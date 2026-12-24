// uses-cert: stamp-file GOLD 9E4A-E9BA-70BD-9452
/// @file
/// Interfaces the roaming needs from the Wi-Fi station and from the update.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "boot/boot_error.hpp"
#include "boot/roam_types.hpp"

namespace boot {

/// The Wi-Fi station seen by the roaming: link, scan and move.
// uses-cert: stamp GOLD D56F-ECAA-7AAD-823C
class IWifiRoaming {
public:
    /// Lets the concrete station release its resources.
    virtual ~IWifiRoaming() = default;

    /// The node the station is joined to, empty when not connected.
    [[nodiscard]] virtual std::optional<LinkInfo> linkInfo() const = 0;

    /// Nodes of the joined network on every channel, by a scan.
    [[nodiscard]] virtual std::expected<std::vector<ApCandidate>, BootError>
    scan() = 0;

    /// Reconnects to the given node of the same network. ScanBusy when the
    /// radio is taken: nothing was done.
    [[nodiscard]] virtual std::expected<void, BootError> connectTo(
        const Bssid& bssid) = 0;

    /// Frees the station from the node it was pinned to, so that a later
    /// join may pick any node of the network.
    [[nodiscard]] virtual std::expected<void, BootError> releaseNode() = 0;
};

/// Tells whether a firmware update is being received.
// uses-cert: stamp GOLD E9DF-D95D-E8BD-EF1B
class IOtaState {
public:
    /// Lets the concrete source release its resources.
    virtual ~IOtaState() = default;

    /// True while an update is being received. A query only.
    [[nodiscard]] virtual bool inProgress() const = 0;
};

}  // namespace boot
