// uses-cert: stamp-file GOLD 1BE9-05DD-DD12-7BDF
/// @file
/// Joins with newly saved Wi-Fi credentials, without a restart.
#pragma once

#include "boot/credential_presence.hpp"
#include "boot/credential_revision_cell.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credential_source.hpp"
#include "core/periodic.hpp"

namespace boot {

/// Runs on the Wi-Fi task. After a save it gives the station the stored
/// credentials as soon as the link is down, also when the boot found none;
/// a link that works is left alone. A join the station refuses is asked
/// again at the next tick. No restart: a restart of an image still on trial
/// would send the board to the safe image.
// uses-cert: stamp GOLD C89E-6D63-D5C6-F6FC
class SavedCredentialsJoin final : public core::IPeriodic {
public:
    /// The cell, the source, the station and the presence shown by the health
    /// card must outlive this object.
    SavedCredentialsJoin(const CredentialRevisionCell& revisions,
                         const IWifiCredentialSource& source, IWifi& wifi,
                         CredentialPresenceCell& presence) noexcept;

    /// Joins when a save is waiting and the link is down.
    void tick(core::Instant<core::ms> now) override;

private:
    void join(CredentialRevision revision);

    const CredentialRevisionCell& revisions_;
    const IWifiCredentialSource& source_;
    IWifi& wifi_;
    CredentialPresenceCell& presence_;
    CredentialRevision seen_{};
};

}  // namespace boot
