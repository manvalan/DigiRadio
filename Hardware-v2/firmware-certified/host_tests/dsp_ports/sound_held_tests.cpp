// uses-cert: stamp-file GOLD E074-BF97-8B44-43F1
/// @file
/// Host tests of a held sound as the ports of the DSP tell it.

#include <gtest/gtest.h>

#include <array>
#include <utility>

#include "dsp_ports/profile_mapping.hpp"
#include "dsp_ports/sound_hold_adapter.hpp"
#include "dsp_ports/volume_adapter.hpp"
#include "dsp_ports_test_constants.hpp"
#include "scripted_dsp.hpp"

namespace {

using api::PortFailure;
using dsp::DspError;

constexpr std::array kTold{
    std::pair{DspError::HeldStopping, PortFailure::HeldStopping},
    std::pair{DspError::HeldSleepFade, PortFailure::HeldSleepFade},
    std::pair{DspError::HeldDspDownload, PortFailure::HeldDspDownload},
    std::pair{DspError::HeldOta, PortFailure::HeldOta},
    std::pair{DspError::HeldRestart, PortFailure::HeldRestart},
    std::pair{DspError::HeldStandby, PortFailure::HeldStandby}};

}  // namespace

// uses-cert: stamp GOLD 5354-19B4-2947-5F63
TEST(SoundHeld, ReachesTheHttpPortWithItsReason)
{
    for (const auto& [cause, told] : kTold) {
        EXPECT_EQ(dsp_ports::portFailureOf(cause), told);
    }
}

// uses-cert: stamp GOLD BC09-E1EF-610B-FAF4
TEST(SoundHeld, TellsTheServicesToTryTheVolumeLater)
{
    for (const auto& [cause, told] : kTold) {
        dsp::AudioMailbox mailbox;
        dsp_ports::test::ScriptedDsp chip{mailbox, std::unexpected(cause)};
        dsp_ports::VolumeAdapter adapter{mailbox};
        EXPECT_EQ(adapter.setVolume(dsp_ports::test::kAskedLevel),
            std::unexpected(svc::VolumeError::NotReady));
    }
}

// uses-cert: stamp GOLD C727-A376-3393-CB2B
TEST(SoundHeld, TheAdapterHoldsItsOwnReasonOnly)
{
    dsp::SoundHold gate;
    gate.hold(dsp::HoldReason::Ota);
    dsp_ports::SoundHoldAdapter fading{gate, dsp::HoldReason::SleepFade};
    fading.hold();
    EXPECT_EQ(gate.reason(), dsp::HoldReason::SleepFade);
    fading.release();
    EXPECT_EQ(gate.reason(), dsp::HoldReason::Ota);
}
