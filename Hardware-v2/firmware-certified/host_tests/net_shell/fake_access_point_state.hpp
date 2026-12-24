// uses-cert: stamp-file GOLD 62B2-650D-2749-4840
/// @file
/// An access point whose state the test sets.
#pragma once

#include "net_shell/switched_page.hpp"

namespace net_shell_test {

/// Answers the state it holds.
// uses-cert: stamp GOLD C185-CED9-1272-3FD6
class FakeAccessPointState final : public net_shell::IAccessPointState {
public:
    /// The state last set.
    // uses-cert: stamp GOLD 916B-3242-FDAB-2B30
    [[nodiscard]] net_shell::AccessPointState accessPoint()
        const noexcept override
    {
        return state;
    }

    /// Set by the test.
    net_shell::AccessPointState state = net_shell::AccessPointState::Off;
};

}  // namespace net_shell_test
