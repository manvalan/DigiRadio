// uses-cert: stamp-file GOLD 80A0-78AC-1357-71AB
/// @file
/// The roaming interface of the core over the ESP-IDF seam.

#include "boot_shell/esp_wifi_roaming.hpp"

#include <utility>

namespace boot_shell {

// uses-cert: stamp GOLD 80B8-23F5-ED87-64A3
EspWifiRoaming::EspWifiRoaming(IEspRoamingApi& api) noexcept : api_(api)
{
}

// uses-cert: stamp GOLD 585C-2EE0-702E-A79D
std::optional<boot::LinkInfo> EspWifiRoaming::linkInfo() const
{
    return api_.linkInfo();
}

std::expected<std::vector<boot::ApCandidate>, boot::BootError>
// uses-cert: stamp GOLD 3000-DF28-608B-8F3A
EspWifiRoaming::scan()
{
    auto nodes = api_.scanJoinedNetwork();
    if (!nodes) {
        return std::unexpected(boot::BootError::ScanFailed);
    }
    return *std::move(nodes);
}

// uses-cert: stamp GOLD 20B7-A968-2E12-8551
std::expected<void, boot::BootError> EspWifiRoaming::connectTo(
    const boot::Bssid& bssid)
{
    if (!api_.joinNode(bssid)) {
        return std::unexpected(boot::BootError::RoamFailed);
    }
    return {};
}

// uses-cert: stamp GOLD C9B7-4F47-4CB5-36AB
std::expected<void, boot::BootError> EspWifiRoaming::releaseNode()
{
    if (!api_.releaseNode()) {
        return std::unexpected(boot::BootError::RoamFailed);
    }
    return {};
}

}  // namespace boot_shell
