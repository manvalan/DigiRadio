// uses-cert: stamp-file GOLD 4400-D192-C69B-7F88
/// @file
/// An access point whose state the test sets.
#pragma once

#include "net_shell/switched_page.hpp"

namespace net_shell_test {

/// Answers the state it holds.
// uses-cert: stamp GOLD 43AA-ECEA-C8F5-6D10
class FakeAccessPointState final : public net_shell::IAccessPointState {
public:
    /// The state last set.
    // uses-cert: stamp GOLD DAE4-4C5E-9ED4-522D
    [[nodiscard]] net_shell::AccessPointState accessPoint()
        const noexcept override
    {
        return state;
    }

    /// Set by the test.
    net_shell::AccessPointState state = net_shell::AccessPointState::Off;
};

}  // namespace net_shell_test
