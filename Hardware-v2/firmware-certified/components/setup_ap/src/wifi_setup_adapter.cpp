// uses-cert: stamp-file GOLD B677-35FC-EEB4-1A68
/// @file
/// Gate and save of the credentials.

#include "setup_ap/wifi_setup_adapter.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD AAF1-CD7D-E8AE-3788
WifiSetupAdapter::WifiSetupAdapter(boot::IWifiCredentialSink& sink,
                                   const boot::IOtaState& update) noexcept
    : sink_(sink), update_(update)
{
}

// uses-cert: stamp GOLD 8926-7C8B-0C6F-B79C
std::expected<void, api::PortFailure> WifiSetupAdapter::store(
    const boot::WifiCredentials& credentials)
{
    if (update_.inProgress()) {
        return std::unexpected(api::PortFailure::Busy);
    }
    if (!sink_.save(credentials)) {
        return std::unexpected(api::PortFailure::StoreFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 9318-371B-C8D7-EECC
std::expected<void, api::PortFailure> WifiSetupAdapter::forget()
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

}  // namespace setup_ap
