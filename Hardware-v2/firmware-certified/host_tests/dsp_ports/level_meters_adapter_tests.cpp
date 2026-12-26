// uses-cert: stamp-file GOLD 0719-97FD-A659-3F82
/// @file
/// The meters the app reads, from the sweep the DSP task published.

#include <gtest/gtest.h>

#include <cstddef>
#include <thread>

#include "api/mixer_codec.hpp"
#include "dsp/meter_level.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/level_meters_adapter.hpp"
#include "fake_mixer.hpp"
#include "fakes.hpp"
#include "level_meters_test_constants.hpp"
#include "task_bench.hpp"
#include "task_thread.hpp"

namespace {

using namespace dsp_ports::meter_test;
using api::PortFailure;

/// A sweep whose meters and bands all differ.
// uses-cert: stamp GOLD B076-BD25-C2A5-2BC7
dsp::MeterSweep steppedSweep()
{
    dsp::MeterSweep sweep;
    sweep.at = dsp::BootInstant{kTaken};
    int tenths = kFirstTenths;
    for (auto& level : sweep.meters) {
        level = core::Level<core::ddBFS>{tenths};
        tenths += kStepTenths;
    }
    tenths = kFirstBandTenths;
    for (auto& level : sweep.bands) {
        level = core::Level<core::ddBFS>{tenths};
        tenths += kStepTenths;
    }
    return sweep;
}

/// The adapter over a snapshot written by the test.
// uses-cert: stamp GOLD 3126-B167-A16D-BE81
class LevelMetersAdapterTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD C369-8FF5-3744-A2D8
    LevelMetersAdapterTest() { clock_.advance(kTaken); }

    /// Publishes a status in this state.
    // uses-cert: stamp GOLD 0C1B-934A-593C-C58D
    void publish(dsp::DspState state)
    {
        dsp::DspSnapshot status;
        status.state = state;
        snapshot_.publish(status);
    }

    /// A running DSP with the stepped sweep.
    // uses-cert: stamp GOLD C049-F7F7-12C4-0B65
    void publishSweep()
    {
        publish(dsp::DspState::Running);
        snapshot_.publishMeters(steppedSweep());
    }

    dsp::AudioSnapshot snapshot_;
    dsp::MeterDemand demand_;
    dsp::fakes::FakeDspClock clock_;
    dsp_ports::LevelMetersAdapter meters_{snapshot_, demand_, clock_};
};

// uses-cert: stamp GOLD 432D-F13C-3FD6-435E
TEST_F(LevelMetersAdapterTest, WithoutTheSupplyBothSayAnalogOff)
{
    publish(dsp::DspState::AnalogOff);
    EXPECT_EQ(meters_.levels().error(), PortFailure::AnalogOff);
    EXPECT_EQ(meters_.vu().error(), PortFailure::AnalogOff);
}

// uses-cert: stamp GOLD 3B98-8331-A23B-D507
TEST_F(LevelMetersAdapterTest, WithoutASweepNothingIsInvented)
{
    publish(dsp::DspState::Running);
    EXPECT_EQ(meters_.levels().error(), PortFailure::Unavailable);
    EXPECT_EQ(meters_.vu().error(), PortFailure::Unavailable);
}

/// Running with the audio read: the sweep is only not taken yet.
// uses-cert: stamp GOLD A62F-BC51-70B8-C5FA
TEST_F(LevelMetersAdapterTest, ARunningDspWithoutASweepIsWarming)
{
    dsp::DspSnapshot status;
    status.state = dsp::DspState::Running;
    status.audio = dsp::AudioSettings{};
    snapshot_.publish(status);
    EXPECT_EQ(meters_.levels().error(), PortFailure::Warming);
    EXPECT_EQ(meters_.vu().error(), PortFailure::Warming);
}

/// A program that failed after its audio was read is not warming up: the
/// measure cannot be had.
// uses-cert: stamp GOLD 7034-34A4-22B0-F37B
TEST_F(LevelMetersAdapterTest, AFailedDspWithItsAudioReadIsNotWarming)
{
    dsp::DspSnapshot status;
    status.state = dsp::DspState::Failed;
    status.audio = dsp::AudioSettings{};
    snapshot_.publish(status);
    EXPECT_EQ(meters_.levels().error(), PortFailure::Unavailable);
    EXPECT_EQ(meters_.vu().error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD DB7C-86BB-FF16-75D4
TEST_F(LevelMetersAdapterTest, AnOldSweepIsNotShown)
{
    publishSweep();
    clock_.advance(dsp_ports::kMeterMaxAge);
    EXPECT_TRUE(meters_.levels());
    clock_.advance(kTick);
    EXPECT_EQ(meters_.levels().error(), PortFailure::Unavailable);
    EXPECT_EQ(meters_.vu().error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD D8A9-1B1E-027C-499A
TEST_F(LevelMetersAdapterTest, ASilentMeterReachesTheMixerAsAFiniteNumber)
{
    publish(dsp::DspState::Running);
    dsp::MeterSweep sweep;
    sweep.at = dsp::BootInstant{kTaken};
    sweep.meters.fill(dsp::meterLevel(dsp::ParamWord{0}));
    snapshot_.publishMeters(sweep);
    const api_test::FakeMixer mixer;

    const auto vu = meters_.vu();
    ASSERT_TRUE(vu);
    const auto body = api::serializeMixer(mixer.view(), *vu);

    EXPECT_NE(body.find(R"("meter_db":[-120.0,-120.0])"), std::string::npos)
        << body;
    EXPECT_EQ(body.find("null"), std::string::npos) << body;
}

// uses-cert: stamp GOLD 441E-683B-7A40-1D26
TEST_F(LevelMetersAdapterTest, MapsTheMetersIntoTheLevelsInDbfs)
{
    publishSweep();
    const auto levels = meters_.levels();
    ASSERT_TRUE(levels);
    EXPECT_EQ(levels->radio.left.db, kRadioLeftDb);
    EXPECT_EQ(levels->radio.right.db, kRadioRightDb);
    EXPECT_EQ(levels->bluetooth.left.db, kBluetoothLeftDb);
    EXPECT_EQ(levels->output.left.db, kOutBluetoothLeftDb);
}

// uses-cert: stamp GOLD A9FA-2D51-6F0D-2171
TEST_F(LevelMetersAdapterTest, MapsTheMetersAndTheBandsIntoTheVu)
{
    publishSweep();
    const auto vu = meters_.vu();
    ASSERT_TRUE(vu);
    EXPECT_EQ(vu->radio.left.db, kRadioLeftDb);
    EXPECT_EQ(vu->bluetooth.left.db, kBluetoothLeftDb);
    EXPECT_EQ(vu->esp32.left.db, kEsp32LeftDb);
    EXPECT_EQ(vu->outBluetooth.left.db, kOutBluetoothLeftDb);
    EXPECT_EQ(vu->outLine.right.db, kOutLineRightDb);
    EXPECT_EQ(vu->bands.front().db, kFirstBandDb);
    EXPECT_EQ(vu->bands.back().db, kLastBandDb);
}

// uses-cert: stamp GOLD 749F-8911-BFE4-C80D
TEST_F(LevelMetersAdapterTest, ACallForTheLevelsIsADemand)
{
    EXPECT_FALSE(demand_.fresh(clock_.now()));
    static_cast<void>(meters_.levels());
    EXPECT_TRUE(demand_.fresh(clock_.now()));
}

// uses-cert: stamp GOLD AE46-86C7-F363-15B8
TEST_F(LevelMetersAdapterTest, ACallForTheVuIsADemand)
{
    static_cast<void>(meters_.vu());
    EXPECT_TRUE(demand_.fresh(clock_.now()));
}

/// The request thread and the DSP task share the demand and the snapshot;
/// also run under ThreadSanitizer.
// uses-cert: stamp GOLD FAAD-43F8-8B1F-BF47
TEST(LevelMetersAdapterThreads, TheTaskSweepsWhatARequestAsksFor)
{
    dsp::test::TaskBench bench;
    bench.task.tick();
    bench.board.clock.advance(dsp::kMeterQuietAfterCommand);
    const dsp_ports::LevelMetersAdapter meters{
        bench.snapshot, bench.demand, bench.board.clock};
    std::jthread task(dsp_ports::test::runTask, std::ref(bench.task));
    bool seen = false;
    for (int look = 0; look < kLooks && !seen; ++look) {
        seen = meters.vu().has_value();
        std::this_thread::sleep_for(kTick);
    }
    EXPECT_TRUE(seen);
}

}  // namespace
