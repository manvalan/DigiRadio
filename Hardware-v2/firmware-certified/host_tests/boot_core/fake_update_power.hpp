// uses-cert: stamp-file GOLD 19BF-6F2F-9DAB-6B3C
/// @file
/// A power for updates that the test sets.
#pragma once

#include "boot/update_power.hpp"

namespace fakes {

/// Answers what the test set; Enough until it sets another.
// uses-cert: stamp GOLD 97D9-F356-4B1B-347E
class FakeUpdatePower final : public boot::IUpdatePower {
public:
    /// Sets what now() answers.
    // uses-cert: stamp GOLD ED61-0BDF-5E30-5997
    void set(boot::UpdatePower power) noexcept { power_ = power; }

    /// The power set last.
    // uses-cert: stamp GOLD 6834-E866-9433-3AB5
    [[nodiscard]] boot::UpdatePower now() const noexcept override
    {
        return power_;
    }

private:
    boot::UpdatePower power_{boot::UpdatePower::Enough};
};

}  // namespace fakes
