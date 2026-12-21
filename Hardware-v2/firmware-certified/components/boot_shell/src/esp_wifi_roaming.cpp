// uses-cert: stamp-file GOLD 0D48-C303-9064-6551
/// @file
/// The roaming interface of the core over the ESP-IDF seam.

#include "boot_shell/esp_wifi_roaming.hpp"

#include <utility>

namespace boot_shell {

// uses-cert: stamp GOLD D908-37CC-09AA-1168
EspWifiRoaming::EspWifiRoaming(IEspRoamingApi& api) noexcept : api_(api)
{
}

// uses-cert: stamp GOLD AF0F-ED00-846B-98A6
std::optional<boot::LinkInfo> EspWifiRoaming::linkInfo() const
{
    return api_.linkInfo();
}

std::expected<std::vector<boot::ApCandidate>, boot::BootError>
// uses-cert: stamp GOLD FBF6-EEC4-DAFC-ACBA
EspWifiRoaming::scan()
{
    auto nodes = api_.scanJoinedNetwork();
    if (!nodes) {
        return std::unexpected(boot::BootError::ScanFailed);
    }
    return *std::move(nodes);
}

// uses-cert: stamp GOLD 62B7-AE7E-31E9-3948
std::expected<void, boot::BootError> EspWifiRoaming::connectTo(
    const boot::Bssid& bssid)
{
    if (!api_.joinNode(bssid)) {
        return std::unexpected(boot::BootError::RoamFailed);
    }
    return {};
}

}  // namespace boot_shell
