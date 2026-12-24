// uses-cert: stamp-file GOLD 6A34-354C-D9F9-F4A9
/// @file
/// A firmware update a test switches on and off.
#pragma once

#include "boot/wifi_roaming.hpp"

namespace setup_ap_test {

/// Says what the test set.
// uses-cert: stamp GOLD 2819-71DC-36AB-3BF4
class FakeUpdateState : public boot::IOtaState {
public:
    /// Starts receiving an image.
    // uses-cert: stamp GOLD 4D97-6002-D428-1BDC
    void begin() noexcept { running_ = true; }

    /// True after begin().
    // uses-cert: stamp GOLD 8A60-6483-77D3-6FDE
    [[nodiscard]] bool inProgress() const override { return running_; }

private:
    bool running_ = false;
};

}  // namespace setup_ap_test
