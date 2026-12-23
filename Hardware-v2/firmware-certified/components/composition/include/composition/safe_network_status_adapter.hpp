// uses-cert: stamp-file GOLD B7E1-1843-68DA-5CEE
/// @file
/// Tells the update page where the copy of the home network stands.
#pragma once

#include "api/safe_network_status.hpp"
#include "boot/mirror_status_cell.hpp"

namespace composition {

/// Reads the state published by the copy on the Wi-Fi task and gives it as
/// the port of the API names it. Neither names the network.
// uses-cert: stamp GOLD 7557-683C-6EDD-0EFD
class SafeNetworkStatusAdapter final : public api::ISafeNetworkStatus {
public:
    /// Reads the cell, which must outlive the adapter.
    explicit SafeNetworkStatusAdapter(
        const boot::MirrorStatusCell& status) noexcept;

    /// Where the copy stands. MirrorOutcome::Unfit is ValueNotCopyable.
    [[nodiscard]] api::SafeNetworkState state() const noexcept override;

private:
    const boot::MirrorStatusCell& status_;
};

}  // namespace composition
