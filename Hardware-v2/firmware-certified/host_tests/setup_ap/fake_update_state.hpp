// uses-cert: stamp-file GOLD 5A45-8CCD-1164-2BCE
/// @file
/// A firmware update a test switches on and off.
#pragma once

#include "boot/wifi_roaming.hpp"

namespace setup_ap_test {

/// Says what the test set.
// uses-cert: stamp GOLD B435-0470-288E-5FA1
class FakeUpdateState : public boot::IOtaState {
public:
    /// Starts receiving an image.
    // uses-cert: stamp GOLD DCB0-5223-44BD-B289
    void begin() noexcept { running_ = true; }

    /// True after begin().
    // uses-cert: stamp GOLD 41A8-39EE-E057-E820
    [[nodiscard]] bool inProgress() const override { return running_; }

private:
    bool running_ = false;
};

}  // namespace setup_ap_test
