// uses-cert: stamp-file GOLD 8BB9-8DCE-7FA4-34A8
/// @file
/// The credentials written on the setup page, given to their sink.
#pragma once

#include <expected>

#include "api/wifi_setup.hpp"
#include "boot/wifi_credential_sink.hpp"
#include "boot/wifi_roaming.hpp"

namespace setup_ap {

/// Saves through the sink of the production credentials, the one that
/// announces the save so that the station joins without a restart.
// uses-cert: stamp GOLD 9E10-E076-2684-9941
class WifiSetupAdapter : public api::IWifiSetup {
public:
    /// The sink and the state of the update must outlive the adapter.
    WifiSetupAdapter(boot::IWifiCredentialSink& sink,
                     const boot::IOtaState& update) noexcept;

    /// Busy during an update, with nothing written.
    [[nodiscard]] std::expected<void, api::PortFailure> store(
        const boot::WifiCredentials& credentials) override;

    /// NotAvailable: the sink replaces credentials and never erases them.
    [[nodiscard]] std::expected<void, api::PortFailure> forget() override;

private:
    boot::IWifiCredentialSink& sink_;
    const boot::IOtaState& update_;
};

}  // namespace setup_ap
