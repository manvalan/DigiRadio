// uses-cert: stamp-file GOLD 00F4-D5CE-1606-71D0
/// @file
/// Hardware random bytes forwarder.

#include "ble_shell/idf_random_source.hpp"

#include "esp_random.h"

namespace ble_shell {

// uses-cert: stamp GOLD 299D-4552-3576-65F3
std::expected<void, ble_maint::RandomError> IdfRandomSource::fill(
    std::span<std::uint8_t> bytes)
{
    esp_fill_random(bytes.data(), bytes.size());
    return {};
}

}  // namespace ble_shell
