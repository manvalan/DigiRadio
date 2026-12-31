// uses-cert: stamp-file GOLD F3F1-88B1-9F3A-EE1C
/// @file
/// Host tests of the gate of the ROM download over the busy flash.

#include <gtest/gtest.h>

#include "usb/busy_flash_gate.hpp"

namespace {

/// A state of the flash the test sets.
// uses-cert: stamp GOLD 00F7-A260-57F2-0049
class SetBusy final : public boot::IOtaState {
public:
    /// What the test set.
    // uses-cert: stamp GOLD EBB2-88C1-EB9B-5455
    [[nodiscard]] bool inProgress() const override { return busy; }

    /// Whether an update is being written.
    bool busy{false};
};

}  // namespace

/// A quiet flash lets the download start.
// uses-cert: stamp GOLD 02C1-C169-AFB5-1A9D
TEST(BusyFlashGate, QuietFlashLetsTheDownloadStart)
{
    SetBusy state;
    const usb::BusyFlashGate gate{state};
    EXPECT_TRUE(gate.mayEnter());
}

/// An update or the installer in progress refuses it.
// uses-cert: stamp GOLD 28BD-CEA5-53C7-7B5D
TEST(BusyFlashGate, BusyFlashRefusesIt)
{
    SetBusy state;
    state.busy = true;
    const usb::BusyFlashGate gate{state};
    EXPECT_FALSE(gate.mayEnter());
}
