// uses-cert: stamp-file GOLD 3171-BBE7-FF9C-1D35
/// @file
/// Takes into the production credentials the safe network the station got an
/// address on, and publishes where the joined network comes from.
#pragma once

#include <optional>

#include "boot/credential_revision_cell.hpp"
#include "boot/joined_network_record.hpp"
#include "boot/linked_network.hpp"
#include "boot/saved_network.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credential_sink.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_status.hpp"
#include "core/periodic.hpp"

namespace boot {

/// The production credentials, to read and to replace.
// uses-cert: stamp GOLD 46AB-579A-5597-9E78
struct ProductionStore {
    /// What is stored.
    const IWifiCredentialSource& stored;
    /// Replaces it, all or nothing.
    IWifiCredentialSink& sink;
};

/// What the adoption works over. All of them must outlive it.
// uses-cert: stamp GOLD 737C-5A61-DBDC-803A
struct AdoptionParts {
    /// Whether the station holds an address.
    const IWifi& station;
    /// The network of the last accepted join.
    const JoinedNetworkRecord& joined;
    /// The network the station is associated with.
    const ILinkedNetwork& link;
    /// The production credentials.
    ProductionStore production;
    /// The safe credentials, read only.
    const IWifiCredentialSource& safe;
    /// The saves a person made since the boot.
    const CredentialRevisionCell& revisions;
    /// Where the origin is published.
    WifiStatusCell& status;
};

/// Runs on the Wi-Fi task. Once for each join that got an address, it finds
/// where the network comes from. A network held by the safe copy alone is
/// saved into the production credentials, unless a person saved credentials
/// since the boot or the production record cannot be read. The safe copy is
/// never written and nothing is erased.
// uses-cert: stamp GOLD DADC-CAB8-B167-5F03
class SafeCopyAdoption final : public core::IPeriodic {
public:
    /// Works over the parts.
    explicit SafeCopyAdoption(const AdoptionParts& parts) noexcept;

    /// Looks at the link; adopts and publishes.
    void tick(core::Instant<core::ms> now) override;

private:
    /// True when the station holds an address by the recorded join.
    [[nodiscard]] bool online() const;

    [[nodiscard]] std::optional<CredentialOrigin> originOf(
        const WifiCredentials& network) const;

    /// Saves the network into the production credentials when it may.
    void adopt(const WifiCredentials& network);

    AdoptionParts parts_;
    std::optional<JoinGeneration> seen_;
    std::optional<CredentialOrigin> origin_;
};

}  // namespace boot
