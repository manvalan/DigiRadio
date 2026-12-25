// uses-cert: stamp-file GOLD 9091-3A21-221D-8F20
/// @file
/// Publishes where the network the station got an address on is stored.
#pragma once

#include <optional>

#include "boot/joined_network_record.hpp"
#include "boot/linked_network.hpp"
#include "boot/saved_network.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_status.hpp"
#include "core/periodic.hpp"

namespace boot {

/// What the report works over. All of them must outlive it.
// uses-cert: stamp GOLD A5DD-EBE2-CFCE-3F3B
struct OriginReportParts {
    /// Whether the station holds an address.
    const IWifi& station;
    /// The network of the last accepted join.
    const JoinedNetworkRecord& joined;
    /// The network the station is associated with.
    const ILinkedNetwork& link;
    /// The production credentials, read only.
    const IWifiCredentialSource& production;
    /// The safe credentials, read only.
    const IWifiCredentialSource& safe;
    /// Where the origin is published.
    WifiStatusCell& status;
};

/// Runs on the Wi-Fi task. Once for each join that got an address, it finds
/// where the network is stored. Nothing is ever written: the saved networks
/// are tried every time, and a network prepared in advance must stay.
// uses-cert: stamp GOLD 67B8-2CD3-A66F-E43B
class JoinedOriginReport final : public core::IPeriodic {
public:
    /// Works over the parts.
    explicit JoinedOriginReport(const OriginReportParts& parts) noexcept;

    /// Looks at the link and publishes.
    void tick(core::Instant<core::ms> now) override;

private:
    /// True when the station holds an address by the recorded join.
    [[nodiscard]] bool online() const;

    [[nodiscard]] std::optional<CredentialOrigin> originOf(
        const WifiCredentials& network) const;

    OriginReportParts parts_;
    std::optional<JoinGeneration> seen_;
    std::optional<CredentialOrigin> origin_;
};

}  // namespace boot
