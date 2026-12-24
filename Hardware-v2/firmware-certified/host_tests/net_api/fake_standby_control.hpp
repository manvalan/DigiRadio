// uses-cert: stamp-file GOLD AC9F-53E5-917B-BFAA
/// @file
/// A fake of the standby port.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "api/standby_control.hpp"

namespace api_test {

/// A standby held in memory that can refuse to be read or changed.
// uses-cert: stamp GOLD 0992-43FD-2EEB-30F2
class FakeStandbyControl final : public api::IStandbyControl {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// State held.
    api::PowerState current = api::PowerState::On;
    /// Every state asked.
    std::vector<api::PowerState> asked;

    /// The state held.
    // uses-cert: stamp GOLD CBCE-D615-2A9D-C226
    [[nodiscard]] std::expected<api::PowerState, api::PortFailure> state()
        const override
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return current;
    }

    /// Takes the state unless a failure is set.
    // uses-cert: stamp GOLD 58AF-37F5-2E47-02EB
    [[nodiscard]] std::expected<void, api::PortFailure> set(
        api::PowerState wanted) override
    {
        asked.push_back(wanted);
        if (failure) {
            return std::unexpected(*failure);
        }
        current = wanted;
        return {};
    }
};

}  // namespace api_test
