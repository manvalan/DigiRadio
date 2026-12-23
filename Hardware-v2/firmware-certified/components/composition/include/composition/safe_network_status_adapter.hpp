// uses-cert: stamp-file GOLD 62E9-4DD0-32E3-4D49
/// @file
/// Tells the update page where the copy of the home network stands.
#pragma once

#include "api/safe_network_status.hpp"
#include "boot/mirror_status_cell.hpp"

namespace composition {

/// Reads the state published by the copy on the Wi-Fi task and gives it as
/// the port of the API names it. Neither names the network.
// uses-cert: stamp GOLD 2ADA-FA23-4DA3-9F22
class SafeNetworkStatusAdapter final : public api::ISafeNetworkStatus {
public:
    /// Reads the cell, which must outlive the adapter.
    explicit SafeNetworkStatusAdapter(
        const boot::MirrorStatusCell& status) noexcept;

    /// Where the copy stands. MirrorOutcome::Unfit has no value in the port
    /// yet: it is told, provisionally, as SsidTooLong.
    [[nodiscard]] api::SafeNetworkState state() const noexcept override;

private:
    const boot::MirrorStatusCell& status_;
};

}  // namespace composition
