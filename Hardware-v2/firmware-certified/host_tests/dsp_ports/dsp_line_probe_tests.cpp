// uses-cert: stamp-file GOLD 4AEC-7931-7824-77AF
/// @file
/// The line probe over the DSP task: slot, mailbox and status.

#include <gtest/gtest.h>

#include <variant>

#include "dsp/audio_constants.hpp"
#include "dsp_ports/dsp_line_probe.hpp"
#include "probe_test_constants.hpp"
#include "scripted_dsp.hpp"

namespace {

using dsp::DspBlocked;
using dsp::ProbeError;
using dsp_ports::test::ScriptedDsp;
using namespace dsp_ports::test;

// uses-cert: stamp GOLD 8070-5933-EAB1-E5B1
dsp::ProbeRequest request()
{
    return {{dsp::MeterId::RadioLeft, dsp::MeterId::RadioRight},
        {core::Delay<core::us>{1}, dsp::MeterReads::fixed(kReads)},
        core::Delay<core::ms>{0}};
}

// uses-cert: stamp GOLD 5027-90EB-1318-51FC
class DspLineProbeTest : public ::testing::Test {
protected:
    /// Publishes a running chip with this volume.
    // uses-cert: stamp GOLD E538-F1BB-653B-34FF
    void running(double volumeDb)
    {
        dsp::DspSnapshot status;
        status.state = dsp::DspState::Running;
        status.audio = dsp::AudioSettings{volumeDb, false,
            dsp::SourceIndex::Radio};
        snapshot_.publish(status);
    }

    // uses-cert: stamp GOLD 305A-5DFE-FEA5-E7B2
    void stateIs(dsp::DspState state)
    {
        dsp::DspSnapshot status;
        status.state = state;
        snapshot_.publish(status);
    }

    dsp::AudioMailbox mailbox_;
    dsp::AudioSnapshot snapshot_;
    dsp::ProbeSlot slot_;
    dsp::SpdifSlot spdif_;
    dsp_ports::DspLineProbe probe_{{mailbox_, snapshot_}, {slot_, spdif_}};
};

// uses-cert: stamp GOLD 7AF2-1B81-14C7-0738
TEST_F(DspLineProbeTest, TheRestorePointIsWhatTheChipWasTold)
{
    running(kChipVolumeDb);
    snapshot_.publishPaths(
        {dsp::MuteState::Muted, dsp::TestSignal::Pink});
    const auto point = probe_.restorePoint();
    ASSERT_TRUE(point);
    EXPECT_EQ(point->volume.value(), kChipVolume);
    EXPECT_EQ(point->output, dsp::MuteState::Muted);
    EXPECT_EQ(point->signal, dsp::TestSignal::Pink);
}

// uses-cert: stamp GOLD 20F5-C9D0-94C2-CFED
TEST_F(DspLineProbeTest, NoRestorePointWhileTheProgramIsLoaded)
{
    for (const auto state : {dsp::DspState::Booting,
             dsp::DspState::Loading, dsp::DspState::Maintenance}) {
        stateIs(state);
        EXPECT_EQ(probe_.restorePoint().error(), DspBlocked::Loading);
    }
}

// uses-cert: stamp GOLD FCED-BAA4-0CA3-2E6E
TEST_F(DspLineProbeTest, NoRestorePointWithoutAKnownRunningChip)
{
    stateIs(dsp::DspState::Failed);
    EXPECT_EQ(probe_.restorePoint().error(), DspBlocked::Unavailable);
    stateIs(dsp::DspState::Running);
    EXPECT_EQ(probe_.restorePoint().error(), DspBlocked::Unavailable);
    running(kImplausibleDb);
    EXPECT_EQ(probe_.restorePoint().error(), DspBlocked::Unavailable);
}

/// A chip just reloaded is silent: ready, though it has no restore point.
// uses-cert: stamp GOLD 3472-A98D-E0F9-12BD
TEST_F(DspLineProbeTest, AProgramIsReadyEvenWithTheVolumeSilent)
{
    stateIs(dsp::DspState::Booting);
    EXPECT_EQ(probe_.programReady().error(), DspBlocked::Loading);
    stateIs(dsp::DspState::Failed);
    EXPECT_EQ(probe_.programReady().error(), DspBlocked::Unavailable);
    running(dsp::kSilenceVolumeDb);
    EXPECT_TRUE(probe_.programReady());
    EXPECT_FALSE(probe_.restorePoint());
}

// uses-cert: stamp GOLD D64A-5296-6D86-BA71
TEST_F(DspLineProbeTest, SendsTheTestSignalAndTheOutputMuteAsCommands)
{
    ScriptedDsp chip{mailbox_};
    ASSERT_TRUE(probe_.setTestSignal(dsp::TestSignal::Tone));
    ASSERT_TRUE(probe_.setOutputMute(dsp::MuteState::Muted));
    const auto seen = chip.commands();
    ASSERT_EQ(seen.size(), 2);
    const auto signal = std::get<dsp::PathCommand>(seen.front());
    EXPECT_EQ(std::get<dsp::SelectTestSignal>(signal).signal,
        dsp::TestSignal::Tone);
    const auto mute = std::get<dsp::PathCommand>(seen.back());
    EXPECT_EQ(std::get<dsp::SetOutputMute>(mute).state,
        dsp::MuteState::Muted);
}

// uses-cert: stamp GOLD 6060-DAA0-C40E-9A14
TEST_F(DspLineProbeTest, AsksTheDspTaskToReloadTheProgram)
{
    ScriptedDsp chip{mailbox_};
    ASSERT_TRUE(probe_.reloadProgram());
    const auto seen = chip.commands();
    ASSERT_EQ(seen.size(), 1);
    EXPECT_TRUE(std::holds_alternative<dsp::ReloadProgram>(seen.front()));
}

// uses-cert: stamp GOLD 31B5-405F-D816-C14F
TEST_F(DspLineProbeTest, AFailedCommandIsAnError)
{
    ScriptedDsp chip{
        mailbox_, std::unexpected(dsp::DspError::NotPowered)};
    EXPECT_EQ(probe_.setTestSignal(dsp::TestSignal::Tone).error(),
        ProbeError::Dsp);
}

// uses-cert: stamp GOLD 8275-C75B-BD96-F594
TEST_F(DspLineProbeTest, ArmLeavesAMeasureThatCollectAnswers)
{
    const auto ticket = probe_.arm(request());
    ASSERT_TRUE(ticket);
    EXPECT_EQ(probe_.arm(request()).error(), ProbeError::Busy);
    const auto pending = slot_.take();
    ASSERT_TRUE(pending);
    const dsp::StereoLevel seen{kSeenLeft, kSeenRight};
    slot_.answer(pending->ticket, seen);
    EXPECT_EQ(probe_.collect(*ticket, kLongWait), seen);
}

// uses-cert: stamp GOLD A2E5-09B7-D47E-0AC3
TEST_F(DspLineProbeTest, CollectTellsATimeoutFromAChipError)
{
    const auto late = probe_.arm(request());
    EXPECT_EQ(probe_.collect(*late, kBriefWait).error(),
        ProbeError::Timeout);
    const auto broken = probe_.arm(request());
    const auto pending = slot_.take();
    slot_.answer(pending->ticket, std::unexpected(dsp::DspError::Spi));
    EXPECT_EQ(probe_.collect(*broken, kLongWait).error(), ProbeError::Dsp);
}

// uses-cert: stamp GOLD AF0E-C8A4-9BB1-C796
TEST_F(DspLineProbeTest, AsksTheDspTaskForTheTransmitterRegisters)
{
    std::jthread task([this](const std::stop_token& stop) {
        while (!stop.stop_requested()) {
            if (const auto pending = spdif_.take()) {
                spdif_.answer(pending->ticket, dsp::SpdifState::Different);
            }
            std::this_thread::yield();
        }
    });
    EXPECT_EQ(probe_.checkSpdif(kLongWait), dsp::SpdifState::Different);
}

}  // namespace
