// uses-cert: stamp-file GOLD E471-ACB5-F825-45FA
/// @file
/// The roaming interface of the core over the ESP-IDF seam.

#include "boot_shell/esp_wifi_roaming.hpp"

#include <utility>

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 82D4-B56A-BB33-194A
EspWifiRoaming::EspWifiRoaming(IEspRoamingApi& api) noexcept : api_(api)
{
}

// uses-cert: stamp GOLD 7B89-E50F-A8EB-2559
std::optional<boot::LinkInfo> EspWifiRoaming::linkInfo() const
{
    return api_.linkInfo();
}

std::expected<std::vector<boot::ApCandidate>, boot::BootError>
// uses-cert: stamp GOLD 2240-1B70-999F-2F87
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

// uses-cert: stamp GOLD 3F29-E5EB-46C4-2C56
std::expected<void, boot::BootError> EspWifiRoaming::connectTo(
    const boot::Bssid& bssid)
{
    if (!api_.joinNode(bssid)) {
        return std::unexpected(boot::BootError::RoamFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 4179-E4FC-7C5F-7390
std::expected<void, boot::BootError> EspWifiRoaming::releaseNode()
{
    if (!api_.releaseNode()) {
        return std::unexpected(boot::BootError::RoamFailed);
    }
    return {};
}

}  // namespace boot_shell
