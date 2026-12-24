// uses-cert: stamp-file GOLD 2421-9B54-9936-F9C4
/// @file
/// Test double of the store of the full charge.
#pragma once

#include <optional>

#include "platform/platform_error.hpp"
#include "power/full_charge.hpp"

namespace power_test {

/// Holds the full charge in memory and counts the writes.
// uses-cert: stamp GOLD C6EC-20F6-572E-74A2
class FakeFullChargeStore final : public power::IFullChargeStore {
public:
    /// The stored value.
    // uses-cert: stamp GOLD C6C5-1990-1E3D-9CE9
    [[nodiscard]] std::optional<power::FullCharge> load() override
    {
        return value;
    }

    /// Stores the value, unless a write is set to fail.
    // uses-cert: stamp GOLD BA50-9167-0CDA-B98E
    [[nodiscard]] platform::PlatformStatus save(
        power::FullCharge full) override
    {
        ++writes;
        if (failing) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        value = full;
        return {};
    }

    /// What load() answers.
    std::optional<power::FullCharge> value{};
    /// Number of calls of save().
    int writes{0};
    /// Whether save() fails.
    bool failing{false};
};

}  // namespace power_test
