// uses-cert: stamp-file GOLD 1810-4E2C-3BFC-D75E
/// @file
/// The exact comparison of the network name of the record.

#include "boot_shell/idf_linked_network.hpp"

#include <algorithm>
#include <cstdint>

namespace boot_shell {

// uses-cert: stamp GOLD 9818-FC77-301B-5106
IdfLinkedNetwork::IdfLinkedNetwork(const IEspApRecordApi& api) noexcept
    : api_(api)
{
}

// uses-cert: stamp GOLD 4BD0-2CD1-870E-6AD6
bool IdfLinkedNetwork::carries(const boot::WifiCredentials& credentials) const
{
    const auto field = api_.ssidField();
    if (!field) {
        return false;
    }
    return std::ranges::equal(
        field->begin(), std::ranges::find(*field, 0),
        credentials.ssid().begin(), credentials.ssid().end(),
        [](std::uint8_t byte, char letter) {
            return byte == static_cast<std::uint8_t>(letter);
        });
}

}  // namespace boot_shell
