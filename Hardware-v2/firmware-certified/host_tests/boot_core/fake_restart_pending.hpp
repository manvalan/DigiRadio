// uses-cert: stamp-file GOLD 730E-7CF8-D7A2-B733
/// @file
/// A pending restart the test sets.
#pragma once

#include "boot/restart_pending.hpp"

namespace fakes {

/// Answers what the test set; No until then.
// uses-cert: stamp GOLD 40CE-1BA6-5C57-7081
class FakeRestartPending final : public boot::IRestartPending {
public:
    /// The set answer.
    // uses-cert: stamp GOLD D11B-B1A5-051F-2B28
    [[nodiscard]] boot::RestartPending pending() const noexcept override
    {
        return value;
    }

    /// What pending() answers.
    boot::RestartPending value{boot::RestartPending::No};
};

/// For the rigs that never restart.
inline const FakeRestartPending kNoRestart{};

}  // namespace fakes
