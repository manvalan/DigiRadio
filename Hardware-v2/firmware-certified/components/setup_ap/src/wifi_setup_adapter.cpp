// uses-cert: stamp-file GOLD 51BF-77AD-D0C8-09C6
/// @file
/// Gate and save of the credentials.

#include "setup_ap/wifi_setup_adapter.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD AA06-3B4A-CD91-AABC
WifiSetupAdapter::WifiSetupAdapter(boot::IWifiCredentialSink& sink,
                                   const boot::IOtaState& update) noexcept
    : sink_(sink), update_(update)
{
}

// uses-cert: stamp GOLD 1A99-C9D9-24AE-D619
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

// uses-cert: stamp GOLD 5ABB-AA50-0C5A-3BC4
std::expected<void, api::PortFailure> WifiSetupAdapter::forget()
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

}  // namespace setup_ap
