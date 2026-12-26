// uses-cert: stamp-file GOLD 6DD3-D01B-1983-5FC1
/// @file
/// Host tests of the permit of the scan: not during an update, a load of the
/// DSP or the switch-off.

#include <gtest/gtest.h>

#include "dsp_ports/radio_quiet_gate.hpp"

namespace {

/// An update the test starts and ends.
// uses-cert: stamp GOLD 66D7-8660-5CCA-35E4
class FakeUpdate final : public boot::IOtaState {
public:
    bool busy = false;

    // uses-cert: stamp GOLD 2214-B2EE-5ED6-9FBC
    [[nodiscard]] bool inProgress() const override { return busy; }
};

/// The gate with the holds of the sound attached.
// uses-cert: stamp GOLD 2B10-2460-C243-77BA
class RadioQuietGateTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 26A7-3019-A465-49EC
    RadioQuietGateTest() { gate_.attach(hold_); }

    FakeUpdate update_;
    dsp::SoundHold hold_;
    dsp_ports::RadioQuietGate gate_{update_};
};

}  // namespace

/// With nothing going on a scan may run.
// uses-cert: stamp GOLD 28BF-ABE4-0B5A-94EE
TEST_F(RadioQuietGateTest, AllowsAQuietBoard)
{
    EXPECT_TRUE(gate_.scanAllowed());
}

/// Not while an image is being received.
// uses-cert: stamp GOLD 5F8D-3D52-ECF0-C764
TEST_F(RadioQuietGateTest, RefusesDuringAnUpdate)
{
    update_.busy = true;
    EXPECT_FALSE(gate_.scanAllowed());
}

/// Not during the switch-off, a load of the DSP or the other holds.
// uses-cert: stamp GOLD CB0E-5504-803E-C398
TEST_F(RadioQuietGateTest, RefusesWhileTheSoundIsHeld)
{
    for (const auto reason :
         {dsp::HoldReason::Stopping, dsp::HoldReason::DspDownload,
          dsp::HoldReason::Ota, dsp::HoldReason::SleepFade}) {
        hold_.hold(reason);
        EXPECT_FALSE(gate_.scanAllowed());
        hold_.release(reason);
        EXPECT_TRUE(gate_.scanAllowed());
    }
}

/// Before the holds exist only the update counts.
// uses-cert: stamp GOLD 60C4-8E51-E109-5C1C
TEST(RadioQuietGate, WithoutHoldsOnlyTheUpdateCounts)
{
    FakeUpdate update;
    const dsp_ports::RadioQuietGate gate{update};
    EXPECT_TRUE(gate.scanAllowed());
    update.busy = true;
    EXPECT_FALSE(gate.scanAllowed());
}
