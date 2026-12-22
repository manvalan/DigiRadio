// uses-cert: stamp-file GOLD F800-2C98-9E38-F136
/// @file
/// A fake of the standby port.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "api/standby_control.hpp"

namespace api_test {

/// A standby held in memory that can refuse to be read or changed.
// uses-cert: stamp GOLD 50AD-9827-DED9-5BFD
class FakeStandbyControl final : public api::IStandbyControl {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// State held.
    api::PowerState current = api::PowerState::On;
    /// Every state asked.
    std::vector<api::PowerState> asked;

    /// The state held.
    // uses-cert: stamp GOLD 41DD-34FE-A8E9-82B1
    [[nodiscard]] std::expected<api::PowerState, api::PortFailure> state()
        const override
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return current;
    }

    /// Takes the state unless a failure is set.
    // uses-cert: stamp GOLD FD03-9AC2-07CD-0C3D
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
