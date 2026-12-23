// uses-cert: stamp-file GOLD 7372-0A21-008B-0565
/// @file
/// The roaming interface of the core over the ESP-IDF seam.

#include "boot_shell/esp_wifi_roaming.hpp"

#include <utility>

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 26B0-74F6-5139-269D
EspWifiRoaming::EspWifiRoaming(IEspRoamingApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD 6428-876C-83B5-B38A
std::optional<boot::LinkInfo> EspWifiRoaming::linkInfo() const
{
    return api_.linkInfo();
}

std::expected<std::vector<boot::ApCandidate>, boot::BootError>
// uses-cert: stamp GOLD 7D05-9FCD-B8D1-AB74
EspWifiRoaming::scan()
{
    auto nodes = api_.scanJoinedNetwork();
    if (!nodes) {
        return std::unexpected(nodes.error() == kEspErrWifiState
                                   ? boot::BootError::ScanBusy
                                   : boot::BootError::ScanFailed);
    }
    return *std::move(nodes);
}

// uses-cert: stamp GOLD F151-8B2B-4FDF-F450
std::expected<void, boot::BootError> EspWifiRoaming::connectTo(
    const boot::Bssid& bssid)
{
    if (!turn_.tryTake()) {
        return std::unexpected(boot::BootError::ScanBusy);
    }
    const auto joined = api_.joinNode(bssid);
    turn_.release();
    if (!joined) {
        return std::unexpected(boot::BootError::RoamFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 3B8A-5468-E4EA-3AB0
std::expected<void, boot::BootError> EspWifiRoaming::releaseNode()
{
    if (!api_.releaseNode()) {
        return std::unexpected(boot::BootError::RoamFailed);
    }
    return {};
}

}  // namespace boot_shell
