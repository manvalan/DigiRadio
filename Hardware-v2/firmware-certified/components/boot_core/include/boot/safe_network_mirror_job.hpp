// uses-cert: stamp-file GOLD 78DA-0C83-42A1-5CA3
/// @file
/// Copies the proven home network into the safe Wi-Fi namespace.
#pragma once

#include <optional>

#include "boot/joined_network_record.hpp"
#include "boot/linked_network.hpp"
#include "boot/mirror_decision.hpp"
#include "boot/mirror_status_cell.hpp"
#include "boot/production_newer_mark.hpp"
#include "boot/safe_network_mirror.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_roaming.hpp"
#include "core/periodic.hpp"

namespace boot {

/// The network of the safe image: what it holds, its one writer and the
/// mark that lets another network replace it. All must outlive the job.
// uses-cert: stamp GOLD 56C3-3B27-C557-1D3A
struct SafeNetworkStore {
    /// The network the safe image holds.
    const IWifiCredentialSource& safe;
    /// The only writer of that network.
    ISafeNetworkMirror& mirror;
    /// Set by a user save, cleared by a copy.
    IProductionNewerMark& newer;
};

/// What the job works over. All of them must outlive it.
// uses-cert: stamp GOLD C14D-52E0-19C1-E293
struct MirrorJobParts {
    /// Whether the station holds an address.
    const IWifi& station;
    /// The network of the last accepted join.
    const JoinedNetworkRecord& joined;
    /// The network the station is associated with.
    const ILinkedNetwork& link;
    /// The network of the safe image.
    SafeNetworkStore store;
    /// Whether an update is being received.
    const IOtaState& ota;
    /// Where the state of the copy is published.
    MirrorStatusCell& status;
};

/// Runs on the Wi-Fi task. Once the station has held the link for
/// kMirrorSettle with the same join, by a link that join made, associated
/// all along with the network that join named, it copies that network into
/// the safe namespace when that holds none, or holds another one and the user
/// has saved since the last copy, then reads it back and clears the mark.
/// Never during an update. After a failed write it writes no more until the
/// next boot.
// uses-cert: stamp GOLD 2148-3D38-2851-2123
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
    void replace(const SafeCopyCredentials& image);
    void write(const SafeCopyCredentials& image);
    [[nodiscard]] SafeCopyState stateOf(const WifiCredentials& network) const;

    MirrorJobParts parts_;
    JoinGeneration seen_{};
    std::optional<core::Instant<core::ms>> upSince_{};
    bool done_ = false;
    bool storeFailed_ = false;
};

}  // namespace boot
