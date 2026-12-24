// uses-cert: stamp-file GOLD 6DAD-45A0-0061-EF41
/// @file
/// Opens and closes the access point as the network comes and goes.
#pragma once

#include "boot/credential_presence.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_roaming.hpp"
#include "core/periodic.hpp"
#include "setup_ap/access_point.hpp"
#include "setup_ap/access_point_policy.hpp"
#include "setup_ap/ap_config.hpp"
#include "setup_ap/ap_state_cell.hpp"

namespace setup_ap {

/// What the controller watches. All of them must outlive it.
// uses-cert: stamp GOLD F7A1-2EC2-8B3A-7ECA
struct NetworkSources {
    /// The station.
    const boot::IWifi& station;
    /// Whether credentials are stored.
    const boot::CredentialPresenceCell& presence;
    /// Whether an update is being received.
    const boot::IOtaState& update;
};

/// What the controller is built from. References must outlive it.
// uses-cert: stamp GOLD 35B9-74D5-81CE-9652
struct ControllerParts {
    /// What it watches.
    NetworkSources sources;
    /// What it opens and closes.
    IAccessPoint& accessPoint;
    /// What it opens it with.
    const IApConfigSource& config;
    /// Where it publishes the state.
    ApStateCell& state;
    /// The delays of the policy.
    ApTiming timing;
};

/// Periodic work of the Wi-Fi task, the only one that changes the mode of
/// the radio: it observes, asks the policy and does what it says.
// uses-cert: stamp GOLD 66F8-2441-482A-0310
class AccessPointController final : public core::IPeriodic {
public:
    /// Takes the parts it works with.
    explicit AccessPointController(const ControllerParts& parts) noexcept;

    /// Opens or closes the access point if due at this instant.
    void tick(core::Instant<core::ms> now) override;

private:
    [[nodiscard]] NetworkObservation observe() const;
    void open(core::Instant<core::ms> now);
    void close();
    void fail(ApFault fault, core::Instant<core::ms> now);

    NetworkSources sources_;
    IAccessPoint& accessPoint_;
    const IApConfigSource& config_;
    ApStateCell& state_;
    AccessPointPolicy policy_;
};

}  // namespace setup_ap
