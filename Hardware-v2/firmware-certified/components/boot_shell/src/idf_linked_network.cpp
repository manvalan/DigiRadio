// uses-cert: stamp-file GOLD 7B59-0F0C-EB26-E07B
/// @file
/// The exact comparison of the network name of the record.

#include "boot_shell/idf_linked_network.hpp"

#include <algorithm>
#include <cstdint>

namespace boot_shell {

// uses-cert: stamp GOLD 2C1B-799F-2A23-B603
IdfLinkedNetwork::IdfLinkedNetwork(const IEspApRecordApi& api) noexcept
    : api_(api)
{
}

// uses-cert: stamp GOLD DAA7-8290-3050-DF4C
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
