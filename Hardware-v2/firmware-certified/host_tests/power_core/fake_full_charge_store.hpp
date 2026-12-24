// uses-cert: stamp-file GOLD 738E-15BD-FEF0-78AF
/// @file
/// Test double of the store of the full charge.
#pragma once

#include <optional>

#include "platform/platform_error.hpp"
#include "power/full_charge.hpp"

namespace power_test {

/// Holds the full charge in memory and counts the writes.
// uses-cert: stamp GOLD 2E4D-5C7F-4529-9C73
class FakeFullChargeStore final : public power::IFullChargeStore {
public:
    /// The stored value.
    // uses-cert: stamp GOLD EA37-AAD3-C7A6-C417
    [[nodiscard]] std::optional<power::FullCharge> load() override
    {
        return value;
    }

    /// Stores the value, unless a write is set to fail.
    // uses-cert: stamp GOLD B74B-021E-738A-1052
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
