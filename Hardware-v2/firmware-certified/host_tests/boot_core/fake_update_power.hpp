// uses-cert: stamp-file GOLD 744B-7FD2-327D-EB35
/// @file
/// A power for updates that the test sets.
#pragma once

#include "boot/update_power.hpp"

namespace fakes {

/// Answers what the test set; Enough until it sets another.
// uses-cert: stamp GOLD C97C-E8AD-A700-FE15
class FakeUpdatePower final : public boot::IUpdatePower {
public:
    /// Sets what now() answers.
    // uses-cert: stamp GOLD 0311-2CCD-C93D-359E
    void set(boot::UpdatePower power) noexcept { power_ = power; }

    /// The power set last.
    // uses-cert: stamp GOLD C15B-D98B-A192-7677
    [[nodiscard]] boot::UpdatePower now() const noexcept override
    {
        return power_;
    }

private:
    boot::UpdatePower power_{boot::UpdatePower::Enough};
};

}  // namespace fakes
