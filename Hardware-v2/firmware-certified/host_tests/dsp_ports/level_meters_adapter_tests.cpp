// uses-cert: stamp-file GOLD 5A95-EE53-CBBE-3229
/// @file
/// The meters the app reads, from the sweep the DSP task published.

#include <gtest/gtest.h>

#include <cstddef>
#include <thread>

#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/level_meters_adapter.hpp"
#include "fakes.hpp"
#include "level_meters_test_constants.hpp"
#include "task_bench.hpp"
#include "task_thread.hpp"

namespace {

using namespace dsp_ports::meter_test;
using api::PortFailure;

/// A sweep whose meters and bands all differ.
// uses-cert: stamp GOLD 9BCE-02F1-3202-46B5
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
// uses-cert: stamp GOLD D0C3-6B19-CAD6-45F8
class LevelMetersAdapterTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD B041-90D1-0D0A-3486
    LevelMetersAdapterTest() { clock_.advance(kTaken); }

    /// Publishes a status in this state.
    // uses-cert: stamp GOLD 6388-4DDE-4CB5-3D06
    void publish(dsp::DspState state)
    {
        dsp::DspSnapshot status;
        status.state = state;
        snapshot_.publish(status);
    }

    /// A running DSP with the stepped sweep.
    // uses-cert: stamp GOLD 294A-F687-A1B0-7AD6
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

// uses-cert: stamp GOLD 2F46-9C2D-8081-1268
TEST_F(LevelMetersAdapterTest, WithoutTheSupplyBothSayAnalogOff)
{
    publish(dsp::DspState::AnalogOff);
    EXPECT_EQ(meters_.levels().error(), PortFailure::AnalogOff);
    EXPECT_EQ(meters_.vu().error(), PortFailure::AnalogOff);
}

// uses-cert: stamp GOLD BB66-AC1C-498A-A9A8
TEST_F(LevelMetersAdapterTest, WithoutASweepNothingIsInvented)
{
    publish(dsp::DspState::Running);
    EXPECT_EQ(meters_.levels().error(), PortFailure::Unavailable);
    EXPECT_EQ(meters_.vu().error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 8FE7-47EC-C2FD-9714
TEST_F(LevelMetersAdapterTest, AnOldSweepIsNotShown)
{
    publishSweep();
    clock_.advance(dsp_ports::kMeterMaxAge);
    EXPECT_TRUE(meters_.levels());
    clock_.advance(kTick);
    EXPECT_EQ(meters_.levels().error(), PortFailure::Unavailable);
    EXPECT_EQ(meters_.vu().error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 506D-9588-7E8B-E99F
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

// uses-cert: stamp GOLD BCA9-8526-7300-4E84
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

// uses-cert: stamp GOLD 589D-C3A5-CAA0-7D10
TEST_F(LevelMetersAdapterTest, ACallForTheLevelsIsADemand)
{
    EXPECT_FALSE(demand_.fresh(clock_.now()));
    static_cast<void>(meters_.levels());
    EXPECT_TRUE(demand_.fresh(clock_.now()));
}

// uses-cert: stamp GOLD 755A-51BF-2F0F-14EE
TEST_F(LevelMetersAdapterTest, ACallForTheVuIsADemand)
{
    static_cast<void>(meters_.vu());
    EXPECT_TRUE(demand_.fresh(clock_.now()));
}

/// The request thread and the DSP task share the demand and the snapshot;
/// also run under ThreadSanitizer.
// uses-cert: stamp GOLD 325D-FF77-C54A-C289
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
