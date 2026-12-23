// uses-cert: stamp-file GOLD B0F2-85E4-0976-3065
/// @file
/// Copies the proven home network into the safe Wi-Fi namespace.
#pragma once

#include <optional>

#include "boot/joined_network_record.hpp"
#include "boot/mirror_status_cell.hpp"
#include "boot/safe_network_mirror.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_roaming.hpp"
#include "core/periodic.hpp"

namespace boot {

/// What the job works over. All of them must outlive it.
// uses-cert: stamp GOLD 6223-3A6A-0580-AA4C
struct MirrorJobParts {
    /// Whether the station holds an address.
    const IWifi& station;
    /// The network of the last accepted join.
    const JoinedNetworkRecord& joined;
    /// The network the safe image holds.
    const IWifiCredentialSource& safe;
    /// The only writer of that network.
    ISafeNetworkMirror& mirror;
    /// Whether an update is being received.
    const IOtaState& ota;
    /// Where the state of the copy is published.
    MirrorStatusCell& status;
};

/// Runs on the Wi-Fi task. Once the station has held the link for
/// kMirrorSettle with the same join, it copies that network into the safe
/// namespace, unless it holds it already, and reads it back. Never during an
/// update. After a failed write it writes no more until the next boot.
// uses-cert: stamp GOLD 3766-98F4-209C-4256
class SafeNetworkMirrorJob final : public core::IPeriodic {
public:
    /// Works over the parts.
    explicit SafeNetworkMirrorJob(const MirrorJobParts& parts) noexcept;

    /// Looks at the link and copies when the network is proven.
    void tick(core::Instant<core::ms> now) override;

private:
    void restart() noexcept;
    void follow(JoinGeneration generation) noexcept;
    void mark(core::Instant<core::ms> now) noexcept;
    [[nodiscard]] bool settled(core::Instant<core::ms> now) const noexcept;
    void copy(const WifiCredentials& network);
    void write(const SafeCopyCredentials& image);
    [[nodiscard]] bool holds(const WifiCredentials& network) const;

    MirrorJobParts parts_;
    JoinGeneration seen_{};
    std::optional<core::Instant<core::ms>> upSince_{};
    bool done_ = false;
    bool storeFailed_ = false;
};

}  // namespace boot
