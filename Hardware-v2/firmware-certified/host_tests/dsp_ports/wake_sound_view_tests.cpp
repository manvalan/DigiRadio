// uses-cert: stamp-file GOLD 56FD-8FA6-5BC4-16C5
/// @file
/// Tests of the sound as the wake sequence of an alarm reads it.

#include <array>
#include <limits>

#include <gtest/gtest.h>

#include "../boot_core/fake_restart_pending.hpp"
#include "dsp_ports/wake_sound_view.hpp"
#include "dsp_ports_test_constants.hpp"
#include "wake_sound_test_constants.hpp"

namespace dsp_ports {
namespace {

using svc::WakeHold;

/// An update state the test sets.
// uses-cert: stamp GOLD B4BD-9C69-FFC1-39ED
class SetUpdate final : public boot::IOtaState {
public:
    /// What the test set.
    // uses-cert: stamp GOLD 3579-5B9F-9173-45FF
    [[nodiscard]] bool inProgress() const override { return running; }

    /// Whether an image is being received.
    bool running = false;
};

/// The view over sources the test sets.
// uses-cert: stamp GOLD 82CF-4C30-F2BB-F7A3
struct SoundRig {
    /// Publishes a state with the volume read.
    // uses-cert: stamp GOLD ABC0-567F-E950-6C84
    void publish(dsp::DspState state, double volumeDb)
    {
        dsp::DspSnapshot status;
        status.state = state;
        status.audio =
            dsp::AudioSettings{volumeDb, false, dsp::SourceIndex::Radio};
        snapshot.publish(status);
    }

    dsp::AudioSnapshot snapshot;
    dsp::SoundHold hold;
    SetUpdate update;
    fakes::FakeRestartPending restart;
    const WakeSoundView view{{snapshot, hold, update, restart}};
};

/// Every reason of the alarm.
constexpr std::array kWakeHolds{WakeHold::Stopping, WakeHold::SleepFade,
    WakeHold::DspDownload, WakeHold::Ota, WakeHold::Restart,
    WakeHold::Standby};

/// The same reasons for the gate, in the same order.
constexpr std::array kGateHolds{dsp::HoldReason::Stopping,
    dsp::HoldReason::SleepFade, dsp::HoldReason::DspDownload,
    dsp::HoldReason::Ota, dsp::HoldReason::Restart,
    dsp::HoldReason::Standby};

/// One reason held on the gate alone.
// uses-cert: stamp GOLD 2C45-FD73-AAA9-7D12
class HeldAlone : public ::testing::TestWithParam<std::size_t> {};

}  // namespace

// uses-cert: stamp GOLD F90C-C1DD-09D8-729C
TEST(WakeSoundView, IsReadyOnlyRunningWithTheAudioRead)
{
    SoundRig rig;
    EXPECT_FALSE(rig.view.ready());
    rig.publish(dsp::DspState::Loading, test::kReadDb);
    EXPECT_FALSE(rig.view.ready());
    dsp::DspSnapshot unread;
    unread.state = dsp::DspState::Running;
    rig.snapshot.publish(unread);
    EXPECT_FALSE(rig.view.ready());
    rig.publish(dsp::DspState::Running, test::kReadDb);
    EXPECT_TRUE(rig.view.ready());
}

// uses-cert: stamp GOLD 4E08-F472-BD1D-D0E2
TEST_P(HeldAlone, IsTheOnlyReasonTold)
{
    SoundRig rig;
    rig.publish(dsp::DspState::Running, test::kReadDb);
    rig.hold.hold(kGateHolds.at(GetParam()));

    for (std::size_t other = 0; other < kWakeHolds.size(); ++other) {
        EXPECT_EQ(rig.view.holds(kWakeHolds.at(other)), other == GetParam());
    }
}

INSTANTIATE_TEST_SUITE_P(EveryReason, HeldAlone,
                         ::testing::Range(std::size_t{0}, kWakeHolds.size()));

// uses-cert: stamp GOLD 86A5-080C-BFB4-6BD8
TEST(WakeSoundView, NothingHeldTellsNoReason)
{
    SoundRig rig;
    rig.publish(dsp::DspState::Running, test::kReadDb);

    for (const WakeHold reason : kWakeHolds) {
        EXPECT_FALSE(rig.view.holds(reason));
    }
}

// uses-cert: stamp GOLD BB99-5A16-6B96-C803
TEST(WakeSoundView, AnUpdateBehindTheDownloadIsTold)
{
    SoundRig rig;
    rig.publish(dsp::DspState::Loading, test::kReadDb);
    rig.hold.hold(dsp::HoldReason::DspDownload);
    rig.update.running = true;

    EXPECT_TRUE(rig.view.holds(WakeHold::DspDownload));
    EXPECT_TRUE(rig.view.holds(WakeHold::Ota));
}

// uses-cert: stamp GOLD 0EA8-A19A-882E-F1BB
TEST(WakeSoundView, APendingRestartIsToldBeforeTheGateHoldsIt)
{
    SoundRig rig;
    rig.hold.hold(dsp::HoldReason::Stopping);
    rig.restart.value = core::RestartPending::Yes;

    EXPECT_TRUE(rig.view.holds(WakeHold::Restart));
    EXPECT_TRUE(rig.view.holds(WakeHold::Stopping));
}

// uses-cert: stamp GOLD DE29-CA61-1E49-E077
TEST(WakeSoundView, ALoadingOrLentChipIsADownload)
{
    for (const auto state : {dsp::DspState::Booting, dsp::DspState::Loading,
                             dsp::DspState::Maintenance}) {
        SoundRig rig;
        rig.publish(state, test::kReadDb);
        EXPECT_TRUE(rig.view.holds(WakeHold::DspDownload));
    }
    SoundRig off;
    EXPECT_FALSE(off.view.holds(WakeHold::DspDownload));
}

// The limit the view documents: the gate tells only its first reason.
// uses-cert: stamp GOLD B647-00A9-1C33-A1AA
TEST(WakeSoundView, TheStandbyBehindAnotherReasonIsNotTold)
{
    SoundRig rig;
    rig.hold.hold(dsp::HoldReason::Standby);
    rig.hold.hold(dsp::HoldReason::SleepFade);

    EXPECT_TRUE(rig.view.holds(WakeHold::SleepFade));
    EXPECT_FALSE(rig.view.holds(WakeHold::Standby));
}

// uses-cert: stamp GOLD D63C-793E-3B68-5FAD
TEST(WakeSoundView, TheVolumeIsTheOneReadWhileTheProgramRuns)
{
    SoundRig rig;
    EXPECT_FALSE(rig.view.volume());
    rig.publish(dsp::DspState::Loading, test::kReadDb);
    EXPECT_FALSE(rig.view.volume());
    rig.publish(dsp::DspState::Running, test::kReadDb);

    ASSERT_TRUE(rig.view.volume());
    EXPECT_EQ(rig.view.volume()->value(), test::kReadTenths);
}

// uses-cert: stamp GOLD AC25-CB8F-460B-976E
TEST(WakeSoundView, TheVolumeIsRoundedToTheNearestTenth)
{
    SoundRig rig;
    rig.publish(dsp::DspState::Running, test::kNearAlarmDb);

    ASSERT_TRUE(rig.view.volume());
    EXPECT_EQ(rig.view.volume()->value(), test::kNearAlarmTenths);
}

// uses-cert: stamp GOLD 417E-707F-B814-F9FA
TEST(WakeSoundView, AVolumeOutOfTheRangeIsBroughtInside)
{
    SoundRig rig;
    rig.publish(dsp::DspState::Running, test::kChipSilenceDb);
    EXPECT_EQ(rig.view.volume()->value(), core::VolumeRange::kMin);
    rig.publish(dsp::DspState::Running, test::kTooLoudDb);
    EXPECT_EQ(rig.view.volume()->value(), core::VolumeRange::kMax);
}

// uses-cert: stamp GOLD 6523-50D2-CEB6-CB78
TEST(WakeSoundView, AVolumeThatIsNoNumberIsNotKnown)
{
    SoundRig rig;
    rig.publish(dsp::DspState::Running,
                std::numeric_limits<double>::quiet_NaN());

    EXPECT_FALSE(rig.view.volume());
}

}  // namespace dsp_ports
