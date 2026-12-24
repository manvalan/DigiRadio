// uses-cert: stamp-file GOLD 53BA-202C-0C18-6661
/// @file
/// Hardware random bytes forwarder.

#include "ble_shell/idf_random_source.hpp"

#include "esp_random.h"

namespace ble_shell {

// uses-cert: stamp GOLD 0025-E227-F500-36C7
std::expected<void, ble_maint::RandomError> IdfRandomSource::fill(
    std::span<std::uint8_t> bytes)
{
    esp_fill_random(bytes.data(), bytes.size());
    return {};
}

}  // namespace ble_shell
