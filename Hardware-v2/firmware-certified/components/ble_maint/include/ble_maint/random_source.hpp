// uses-cert: stamp-file GOLD 05F0-1683-D281-24F7
/// @file
/// Seam over the hardware random number generator.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

namespace ble_maint {

/// Why random bytes could not be given.
enum class RandomError {
    /// The generator is not available or failed.
    Unavailable,
};

/// Source of random bytes for salts. The real one forwards to the hardware
/// generator; tests use a fake.
// uses-cert: stamp GOLD EB1F-1AD1-18AC-B72C
class IRandomSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IRandomSource() = default;

    /// Fills every byte with random data, or reports that it could not.
    [[nodiscard]] virtual std::expected<void, RandomError> fill(
        std::span<std::uint8_t> bytes) = 0;
};

}  // namespace ble_maint
