// uses-cert: stamp-file GOLD 09F1-EA93-796A-DC8C
/// @file
/// Host tests of the sound held before a restart or a rejection.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "../boot_core/fakes_io.hpp"
#include "../sound_hold_fake.hpp"
#include "composition/late_sound_hold.hpp"
#include "composition/sound_holding_boot_control.hpp"
#include "dsp_ports/sound_hold_adapter.hpp"

namespace {

using fakes::CallLog;
using fakes::FakeBootControl;

/// Hold that notes itself in the log the fake control writes to.
// uses-cert: stamp GOLD 0F1C-8846-9D2B-CDA8
class LoggedHold final : public svc::ISoundHold {
public:
    // uses-cert: stamp GOLD 5FB6-B26F-83A8-80B6
    explicit LoggedHold(CallLog& log) noexcept : log_(log) {}

    // uses-cert: stamp GOLD 96DF-AF04-641D-C2E9
    void hold() noexcept override { log_.record("sound.hold"); }

    // uses-cert: stamp GOLD A668-FB1A-3F2A-8955
    void release() noexcept override { log_.record("sound.release"); }

private:
    CallLog& log_;
};

/// The decorator over the fake control and the logged hold.
// uses-cert: stamp GOLD 863F-4EE5-7E9F-0A80
struct Rig {
    CallLog log{};
    FakeBootControl inner{log};
    LoggedHold hold{log};
    composition::SoundHoldingBootControl control{inner, hold};
};

using Calls = std::vector<std::string>;

}  // namespace

// uses-cert: stamp GOLD F90B-8196-348F-553F
TEST(SoundHoldingBootControl, HoldsTheSoundBeforeTheRestart)
{
    Rig rig;
    rig.control.restart();
    EXPECT_EQ(rig.log.calls(), (Calls{"sound.hold", "control.restart"}));
}

// uses-cert: stamp GOLD 1396-5902-6278-1634
TEST(SoundHoldingBootControl, HoldsTheSoundBeforeTheRejection)
{
    Rig rig;
    EXPECT_TRUE(rig.control.rejectRunning().has_value());
    EXPECT_EQ(rig.log.calls(), (Calls{"sound.hold", "control.reject"}));
}

// uses-cert: stamp GOLD 6D07-ACB0-86D3-8846
TEST(SoundHoldingBootControl, KeepsTheHoldWhenTheRejectionFails)
{
    Rig rig;
    rig.inner.failReject();
    EXPECT_EQ(rig.control.rejectRunning(),
              std::unexpected(boot::BootError::RejectFailed));
    EXPECT_EQ(rig.log.calls(), (Calls{"sound.hold", "control.reject"}));
}

// uses-cert: stamp GOLD 8FB4-376B-D4BB-D664
TEST(SoundHoldingBootControl, ForwardsTheSelectionWithoutHolding)
{
    Rig rig;
    EXPECT_TRUE(rig.control.selectSlot(boot::SlotNumber{1}).has_value());
    rig.inner.failSelect();
    EXPECT_EQ(rig.control.selectSlot(boot::SlotNumber{1}),
              std::unexpected(boot::BootError::ActivationFailed));
    EXPECT_EQ(rig.log.calls(),
              (Calls{"control.selectSlot.1", "control.selectSlot.1"}));
}

// uses-cert: stamp GOLD F7AA-8436-634A-2388
TEST(SoundHoldingBootControl, ForwardsTheConfirmationWithoutHolding)
{
    Rig rig;
    rig.inner.failConfirm();
    EXPECT_EQ(rig.control.confirmRunning(),
              std::unexpected(boot::BootError::ConfirmFailed));
    EXPECT_EQ(rig.log.calls(), (Calls{"control.confirm"}));
}

// uses-cert: stamp GOLD 8772-4499-8A58-AF39
TEST(SoundHoldingBootControl, TellsTheRestartStateOfTheControl)
{
    Rig rig;
    EXPECT_EQ(rig.control.restartState(), boot::RestartState::Idle);
    rig.inner.setRestartState(boot::RestartState::Immediate);
    EXPECT_EQ(rig.control.restartState(), boot::RestartState::Immediate);
}

// uses-cert: stamp GOLD 34CA-DD2E-071C-E622
TEST(SoundHoldingBootControl, PutsTheRestartReasonOnTheGate)
{
    CallLog log;
    FakeBootControl inner{log};
    dsp::SoundHold gate;
    dsp_ports::SoundHoldAdapter restarting{gate, dsp::HoldReason::Restart};
    composition::LateSoundHold late;
    composition::SoundHoldingBootControl control{inner, late};
    late.attach(restarting);
    EXPECT_FALSE(gate.reason().has_value());
    control.restart();
    EXPECT_EQ(gate.reason(), dsp::HoldReason::Restart);
}

// uses-cert: stamp GOLD 27C7-6742-31A3-EAB0
TEST(LateSoundHold, TakesAtTheAttachAHoldAskedBefore)
{
    composition::LateSoundHold late;
    hold_test::FakeSoundHold target;
    late.hold();
    late.attach(target);
    EXPECT_TRUE(target.held);
}

// uses-cert: stamp GOLD DB91-505A-91BD-D9ED
TEST(LateSoundHold, AttachesFreeWhenNothingAsked)
{
    composition::LateSoundHold late;
    hold_test::FakeSoundHold target;
    late.attach(target);
    EXPECT_FALSE(target.held);
    late.hold();
    EXPECT_TRUE(target.held);
    late.release();
    EXPECT_FALSE(target.held);
}

// uses-cert: stamp GOLD BA9E-8253-BCB7-737B
TEST(LateSoundHold, ForgetsAHoldLiftedBeforeTheAttach)
{
    composition::LateSoundHold late;
    hold_test::FakeSoundHold target;
    late.hold();
    late.release();
    late.attach(target);
    EXPECT_FALSE(target.held);
}
