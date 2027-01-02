// uses-cert: stamp-file GOLD 9E46-F441-A6A3-EA80
/// @file
/// Host tests of the strips at the start-up, and of the speaker volume and
/// the conditions of the optical output the composition gives them.

#include <gtest/gtest.h>

#include <vector>

#include "audio_bench.hpp"
#include "dsp/chip_toslink_conditions.hpp"
#include "dsp/ramped_speaker_level.hpp"
#include "dsp/bridge_ports.hpp"
#include "dsp/strip_start_setup.hpp"
#include "strip_bench.hpp"

namespace {

/// An update that the test starts.
// uses-cert: stamp GOLD B542-5AC6-8157-1EF4
class Update final : public dsp::IUpdateActivity {
public:
    // uses-cert: stamp GOLD 0883-3B6F-CE06-F0F9
    bool inProgress() const override { return receiving; }

    bool receiving = false;
};

using namespace dsp::test;
using dsp::DspError;
using dsp::mixer::OpticalState;
using dsp::mixer::OutputPower;
using dsp::mixer::ToslinkRefusal;

/// A register of the transmitter, which can refuse to answer.
// uses-cert: stamp GOLD 5886-0B3B-D59D-9C71
template <typename Port>
class Transmitter final : public Port {
public:
    // uses-cert: stamp GOLD EBB6-931B-FE4D-8AD0
    std::expected<OutputPower, DspError> read() override { return held; }
    // uses-cert: stamp GOLD 18B1-68D5-1F4E-501B
    std::expected<void, DspError> write(OutputPower power) override
    {
        if (held) {
            held = power;
            return {};
        }
        return std::unexpected(held.error());
    }

    std::expected<OutputPower, DspError> held{OutputPower::On};
};

/// What follows the strips, recording that it ran.
// uses-cert: stamp GOLD D062-77A7-8DFE-09A1
class NextSetup final : public dsp::IProgramSetup {
public:
    // uses-cert: stamp GOLD 9FF9-9B09-D587-0D8A
    std::expected<void, DspError> apply() override
    {
        ++runs;
        return {};
    }

    int runs = 0;
};

/// The supply as the test says.
// uses-cert: stamp GOLD F556-123B-3D7D-6C83
class Supply final : public dsp::IAnalogPower {
public:
    // uses-cert: stamp GOLD E980-281A-41FD-55C7
    bool analogOn() const override { return on; }

    bool on = true;
};

/// The output strips over the fake chip.
// uses-cert: stamp GOLD 8BA6-BFE6-3A53-D856
struct Outputs {
    StripChip chip;
    FakeSpeakerLevel speaker;
    dsp::mixer::OutputStripWriter outputs{
        {chip.safeload, chip.delay, speaker}};
};

/// The optical output over them.
// uses-cert: stamp GOLD 46AF-1509-38ED-C526
struct Optical : Outputs {
    Supply supply;
    dsp::fakes::FakeCoreProbe probe;
    Update update;
    dsp::ChipToslinkConditions conditions{supply, probe, update};
    Transmitter<dsp::mixer::IToslinkEnableRegister> transmitter;
    Transmitter<dsp::mixer::IToslinkPinRegister> pin;
    dsp::mixer::ToslinkPower toslink{
        {transmitter, pin, conditions, outputs}};
};

/// The setup under test.
// uses-cert: stamp GOLD 3A4D-42EF-65DB-7F84
struct StartBench : Optical {
    NextSetup next;
    dsp::StripStartSetup setup{next, outputs, toslink};
};

}  // namespace

/// The optical output is muted and its transmitter off before what follows.
// uses-cert: stamp GOLD 5DA7-8D71-B60C-FADF
TEST(StripStartSetup, LeavesTheOpticalOutputOffAndGoesOn)
{
    StartBench bench;
    ASSERT_TRUE(bench.setup.apply());
    EXPECT_EQ(bench.transmitter.held, OutputPower::Off);
    EXPECT_EQ(bench.pin.held, OutputPower::Off);
    EXPECT_EQ(bench.toslink.state(), OpticalState::Off);
    EXPECT_FALSE(bench.chip.loaded().empty());
    EXPECT_EQ(bench.next.runs, 1);
    EXPECT_TRUE(bench.speaker.asked.empty());
}

/// A transmitter that does not answer does not stop the radio.
// uses-cert: stamp GOLD FC99-CA8A-7422-FE50
TEST(StripStartSetup, ASilentTransmitterDoesNotFailTheStart)
{
    StartBench bench;
    bench.transmitter.held = std::unexpected(DspError::Spi);
    ASSERT_TRUE(bench.setup.apply());
    EXPECT_EQ(bench.toslink.state(), OpticalState::Unknown);
    EXPECT_EQ(bench.next.runs, 1);
}

/// A strip that cannot be written fails the start and nothing follows.
// uses-cert: stamp GOLD EB74-E68D-D3B7-C6DF
TEST(StripStartSetup, AFailedStripFailsTheStart)
{
    StartBench bench;
    bench.chip.bus.failOnCall(1);
    EXPECT_FALSE(bench.setup.apply());
    EXPECT_EQ(bench.next.runs, 0);
}

/// An update being received leaves the transmitter alone.
// uses-cert: stamp GOLD B544-5148-E6F2-AB3A
TEST(ChipToslinkConditions, RefusesDuringAnUpdate)
{
    StartBench bench;
    bench.update.receiving = true;
    EXPECT_EQ(bench.conditions.refusal(), ToslinkRefusal::OtaUpdate);
    bench.supply.on = false;
    EXPECT_EQ(bench.conditions.refusal(), ToslinkRefusal::AnalogOff);
}

/// Without supply or core the transmitter is left alone.
// uses-cert: stamp GOLD 169E-B413-9C88-2143
TEST(ChipToslinkConditions, RefusesWithoutSupplyOrCore)
{
    StartBench bench;
    EXPECT_FALSE(bench.conditions.refusal());
    bench.probe.stop();
    EXPECT_EQ(bench.conditions.refusal(), ToslinkRefusal::CoreNotRunning);
    bench.supply.on = false;
    EXPECT_EQ(bench.conditions.refusal(), ToslinkRefusal::AnalogOff);
}

/// The speaker goes to its volume by the ramp of the master volume.
// uses-cert: stamp GOLD C498-30AB-B473-7E97
TEST(RampedSpeakerLevel, RampsTheMasterVolume)
{
    AudioBench bench;
    dsp::RampedSpeakerLevel speaker{bench.controls};
    const auto level = core::VolumeLevel::make(
        core::Level<core::ddB>{kSpeakerTenths});
    ASSERT_TRUE(speaker.set(*level));
    EXPECT_EQ(bench.controls.volumeDb(), kSpeakerDb);
}
