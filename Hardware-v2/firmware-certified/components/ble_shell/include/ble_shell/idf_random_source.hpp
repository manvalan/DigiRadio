// uses-cert: stamp-file GOLD EF56-C088-077C-427C
/// @file
/// ESP-IDF implementation of the random source: esp_fill_random. Compiled for
/// the target only.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "ble_maint/random_source.hpp"

namespace ble_shell {

/// Fills the bytes from the hardware generator. The generator is a true one
/// while the radio is on, which it is whenever a record is made (the request
/// comes over Wi-Fi).
// uses-cert: stamp GOLD 1CBB-919E-0F42-B3F1
class IdfRandomSource final : public ble_maint::IRandomSource {
public:
    /// Fills every byte with random data.
    [[nodiscard]] std::expected<void, ble_maint::RandomError> fill(
        std::span<std::uint8_t> bytes) override;
};

}  // namespace ble_shell
