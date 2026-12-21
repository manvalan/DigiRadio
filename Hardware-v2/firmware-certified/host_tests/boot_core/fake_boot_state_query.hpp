// uses-cert: stamp-file GOLD D1A9-A885-40BC-689F
/// @file
/// Fake read-only query of the state of the running image, set by the tests.
#pragma once

#include "boot/boot_state_query.hpp"

namespace fakes {

/// Image state that the tests set and the health source reads.
// uses-cert: stamp GOLD B852-B975-0CB9-056C
class FakeBootStateQuery : public boot::IBootStateQuery {
public:
    /// Sets the state the next read returns.
    // uses-cert: stamp GOLD B2BF-7B39-A64F-BF7A
    void setState(boot::BootImageState state) noexcept { state_ = state; }

    /// State set by the test; the read changes nothing.
    // uses-cert: stamp GOLD 1588-52DD-CEB9-49D0
    [[nodiscard]] boot::BootImageState runningState() const noexcept override
    {
        return state_;
    }

private:
    boot::BootImageState state_ = boot::BootImageState::PendingVerify;
};

}  // namespace fakes
