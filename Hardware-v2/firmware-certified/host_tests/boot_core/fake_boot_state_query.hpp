// uses-cert: stamp-file GOLD 9225-52F6-4B34-29A5
/// @file
/// Fake read-only query of the state of the running image, set by the tests.
#pragma once

#include "boot/boot_state_query.hpp"

namespace fakes {

/// Image state that the tests set and the health source reads.
// uses-cert: stamp GOLD B996-AA92-6630-D71E
class FakeBootStateQuery : public boot::IBootStateQuery {
public:
    /// Sets the state the next read returns.
    // uses-cert: stamp GOLD 3CB6-D7A9-4DEE-50ED
    void setState(boot::BootImageState state) noexcept { state_ = state; }

    /// State set by the test; the read changes nothing.
    // uses-cert: stamp GOLD 74F9-6DEB-13B0-58FA
    [[nodiscard]] boot::BootImageState runningState() const noexcept override
    {
        return state_;
    }

private:
    boot::BootImageState state_ = boot::BootImageState::PendingVerify;
};

}  // namespace fakes
