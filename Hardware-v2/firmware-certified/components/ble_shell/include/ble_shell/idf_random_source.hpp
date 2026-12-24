// uses-cert: stamp-file GOLD E9C4-4A31-4FD0-C450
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
// uses-cert: stamp GOLD 867A-8A27-9286-BC2F
class IdfRandomSource final : public ble_maint::IRandomSource {
public:
    /// Fills every byte with random data.
    [[nodiscard]] std::expected<void, ble_maint::RandomError> fill(
        std::span<std::uint8_t> bytes) override;
};

}  // namespace ble_shell
