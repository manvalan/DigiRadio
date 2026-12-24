// uses-cert: stamp-file GOLD 668D-6DBD-2BE5-5D3B
/// @file
/// The roaming interface of the core over the ESP-IDF seam.

#include "boot_shell/esp_wifi_roaming.hpp"

#include <utility>

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 50FA-6A08-6808-36FB
EspWifiRoaming::EspWifiRoaming(IEspRoamingApi& api, ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD CCCA-026B-B377-51FF
std::optional<boot::LinkInfo> EspWifiRoaming::linkInfo() const
{
    return api_.linkInfo();
}

std::expected<std::vector<boot::ApCandidate>, boot::BootError>
// uses-cert: stamp GOLD 7369-1503-7653-9419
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

// uses-cert: stamp GOLD C032-9800-455A-AD39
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

// uses-cert: stamp GOLD 4053-E951-0D13-066D
std::expected<void, boot::BootError> EspWifiRoaming::releaseNode()
{
    if (!api_.releaseNode()) {
        return std::unexpected(boot::BootError::RoamFailed);
    }
    return {};
}

}  // namespace boot_shell
