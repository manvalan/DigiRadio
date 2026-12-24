// uses-cert: stamp-file GOLD 39BD-DDCC-D863-172C
/// @file
/// A pending restart the test sets.
#pragma once

#include "boot/restart_pending.hpp"

namespace fakes {

/// Answers what the test set; No until then.
// uses-cert: stamp GOLD D85E-4C9D-0C09-BA38
class FakeRestartPending final : public boot::IRestartPending {
public:
    /// The set answer.
    // uses-cert: stamp GOLD 9EE1-B46E-3F96-9254
    [[nodiscard]] boot::RestartPending pending() const noexcept override
    {
        return value;
    }

    /// What pending() answers.
    boot::RestartPending value{boot::RestartPending::No};
};

}  // namespace fakes
