// uses-cert: stamp-file GOLD A3FB-EB10-1D27-189A
/// @file
/// A pending restart the test sets.
#pragma once

#include "core/restart_pending.hpp"

namespace fakes {

/// Answers what the test set; No until then.
// uses-cert: stamp GOLD DE9C-656C-E72D-2616
class FakeRestartPending final : public core::IRestartPending {
public:
    /// The set answer.
    // uses-cert: stamp GOLD 9DEA-E957-F73E-9AFF
    [[nodiscard]] core::RestartPending pending() const noexcept override
    {
        return value;
    }

    /// What pending() answers.
    core::RestartPending value{core::RestartPending::No};
};

/// For the rigs that never restart.
inline const FakeRestartPending kNoRestart{};

}  // namespace fakes
