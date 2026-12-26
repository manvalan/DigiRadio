// uses-cert: stamp-file GOLD 0961-18B6-37D9-16DD
/// @file
/// Host tests of the power of the optical output.

#include <gtest/gtest.h>

#include <deque>
#include <optional>

#include "dsp/scene_step_player.hpp"
#include "dsp/toslink_power.hpp"
#include "scene_bench.hpp"
#include "strip_bench.hpp"
#include "toslink_test_constants.hpp"

namespace {

using namespace dsp::test;
using dsp::DspError;
using dsp::MixerOutput;
using dsp::mixer::OpticalState;
using dsp::mixer::OutputPower;
using dsp::mixer::ToslinkRefusal;

/// A transmitter enable that logs into the chip's log.
// uses-cert: stamp GOLD 3D6E-CEC9-DB16-70D1
class FakeTxRegister : public dsp::mixer::IToslinkEnableRegister {
public:
    // uses-cert: stamp GOLD 38B1-E2BC-F68D-4499
    explicit FakeTxRegister(dsp::fakes::CallLog& log) : log_(log) {}

    // uses-cert: stamp GOLD 6055-BBB5-7191-9B1C
    std::expected<OutputPower, DspError> read() override
    {
        log_.emplace_back(kLoggedTxRead);
        if (failRead) {
            return std::unexpected(DspError::Spi);
        }
        return held;
    }

    // uses-cert: stamp GOLD 7FE3-DBA2-DA64-E258
    std::expected<void, DspError> write(OutputPower power) override
    {
        log_.emplace_back(
            power == OutputPower::On ? kLoggedTxOn : kLoggedTxOff);
        if (failWrite) {
            return std::unexpected(DspError::Spi);
        }
        if (ignored > 0) {
            --ignored;
        } else {
            held = power;
        }
        return {};
    }

    OutputPower held = OutputPower::Off;
    /// Writes that do not take.
    std::size_t ignored = 0;
    bool failRead = false;
    bool failWrite = false;

private:
    dsp::fakes::CallLog& log_;
};

/// Conditions that answer what the test set.
// uses-cert: stamp GOLD 394E-7935-F234-7922
class FakeConditions : public dsp::mixer::IToslinkConditions {
public:
    // uses-cert: stamp GOLD 9202-1F87-ABDF-E272
    std::optional<ToslinkRefusal> refusal() const override
    {
        return why;
    }

    std::optional<ToslinkRefusal> why;
};

/// ToslinkPower over the fakes.
// uses-cert: stamp GOLD 5009-42BC-C1B0-C212
struct OpticalBench {
    StripChip chip;
    FakeSpeakerLevel speaker;
    FakeTxRegister tx{chip.log};
    FakeConditions conditions;
    dsp::mixer::OutputStripWriter outputs{
        {chip.safeload, chip.delay, speaker}};
    dsp::mixer::ToslinkPower power{{tx, conditions, outputs}};
};

// uses-cert: stamp GOLD 1B96-4298-984F-6195
class Optical : public ::testing::Test {
protected:
    OpticalBench bench_;
    FakeTxRegister& tx_ = bench_.tx;
    dsp::mixer::ToslinkPower& power_ = bench_.power;
    const dsp::StereoCells mute_ = dsp::mixer::kOutputMuteCellsV6[1];

    // uses-cert: stamp GOLD 0FC7-5F7F-90BB-A859
    std::expected<void, DspError> set(OutputPower wanted)
    {
        return power_.set(MixerOutput::Toslink, wanted);
    }

    /// The register and the mute in the order they were touched.
    // uses-cert: stamp GOLD BBF1-79FB-A653-1493
    std::vector<std::string> touches()
    {
        std::vector<std::string> seen;
        for (const std::string& entry : bench_.chip.log) {
            if (entry.starts_with("txen.") || entry == kLoggedMuteWait) {
                seen.push_back(entry);
            }
        }
        return seen;
    }

    /// The only cells loaded are those of the closed mute.
    // uses-cert: stamp GOLD 407D-7579-8300-B237
    bool onlyMuteClosed()
    {
        return bench_.chip.loaded() == std::vector<Loaded>{
            {mute_.left, kWordMuted}, {mute_.right, kWordMuted}};
    }
};

// uses-cert: stamp GOLD E879-87CE-E7E8-08D8
TEST_F(Optical, OnIsReadMuteWriteReadBackAndTheMuteStaysClosed)
{
    ASSERT_TRUE(set(OutputPower::On));
    EXPECT_EQ(touches(), (std::vector<std::string>{kLoggedTxRead,
        kLoggedMuteWait, kLoggedTxOn, kLoggedTxRead}));
    EXPECT_TRUE(onlyMuteClosed());
    EXPECT_EQ(power_.state(), OpticalState::On);
}

// uses-cert: stamp GOLD 11E7-6E3C-A251-2A19
TEST_F(Optical, OffClosesTheMuteBeforeTheRegister)
{
    tx_.held = OutputPower::On;
    ASSERT_TRUE(set(OutputPower::Off));
    EXPECT_EQ(touches(), (std::vector<std::string>{kLoggedMuteWait,
        kLoggedTxRead, kLoggedTxOff, kLoggedTxRead}));
    EXPECT_TRUE(onlyMuteClosed());
    EXPECT_EQ(power_.state(), OpticalState::Off);
}

// uses-cert: stamp GOLD D7AB-3D2E-BD0D-13A5
TEST_F(Optical, AnOutputAlreadyOnIsOnlyRead)
{
    tx_.held = OutputPower::On;
    ASSERT_TRUE(set(OutputPower::On));
    EXPECT_EQ(bench_.chip.log,
              (dsp::fakes::CallLog{kLoggedTxRead}));
    EXPECT_EQ(power_.state(), OpticalState::On);
}

// uses-cert: stamp GOLD 6F62-87C7-DE03-FF8D
TEST_F(Optical, AnOutputAlreadyOffIsMutedAndNotWritten)
{
    ASSERT_TRUE(set(OutputPower::Off));
    EXPECT_EQ(touches(), (std::vector<std::string>{kLoggedMuteWait,
        kLoggedTxRead}));
    EXPECT_EQ(power_.state(), OpticalState::Off);
}

// uses-cert: stamp GOLD 1E6D-93F6-723B-79C8
TEST_F(Optical, AWriteThatDoesNotTakeIsTriedOnceMore)
{
    tx_.ignored = 1;
    ASSERT_TRUE(set(OutputPower::On));
    EXPECT_EQ(bench_.chip.logged(kLoggedTxOn), kTxAttempts);
    EXPECT_EQ(power_.state(), OpticalState::On);
}

// uses-cert: stamp GOLD 960C-B0D0-A389-7131
TEST_F(Optical, TwoReadbacksThatDisagreeLeaveItUnknownAndMuted)
{
    tx_.ignored = kTxAttempts;
    EXPECT_EQ(set(OutputPower::On).error(), DspError::ReadbackMismatch);
    EXPECT_EQ(bench_.chip.logged(kLoggedTxOn), kTxAttempts);
    EXPECT_EQ(power_.state(), OpticalState::Unknown);
    EXPECT_TRUE(onlyMuteClosed());
}

// uses-cert: stamp GOLD 1CCB-BFC7-4562-9CF6
TEST_F(Optical, EachRefusalTouchesNothing)
{
    const std::array<std::pair<ToslinkRefusal, DspError>, kTxRefusals>
        cases{{
        {ToslinkRefusal::Download, DspError::Busy},
        {ToslinkRefusal::OtaUpdate, DspError::Busy},
        {ToslinkRefusal::AnalogOff, DspError::NotPowered},
        {ToslinkRefusal::CoreNotRunning, DspError::CoreNotRunning},
    }};
    for (const auto& [why, error] : cases) {
        bench_.conditions.why = why;
        EXPECT_EQ(set(OutputPower::On).error(), error);
        EXPECT_EQ(set(OutputPower::Off).error(), error);
    }
    EXPECT_TRUE(bench_.chip.log.empty());
}

// uses-cert: stamp GOLD 8307-CD49-BB7E-4624
TEST_F(Optical, TheOtherOutputsHaveNoPowerToSwitch)
{
    for (const MixerOutput output :
         {MixerOutput::BtSpeaker, MixerOutput::Esp32}) {
        EXPECT_EQ(power_.set(output, OutputPower::Off).error(),
                  DspError::BadArgument);
        EXPECT_EQ(power_.set(output, OutputPower::On).error(),
                  DspError::BadArgument);
    }
    EXPECT_TRUE(bench_.chip.log.empty());
}

// uses-cert: stamp GOLD 3B4D-28DA-D4FD-5C38
TEST_F(Optical, AfterADownloadOffIsWrittenEvenIfItReadsOff)
{
    bench_.conditions.why = ToslinkRefusal::Download;
    ASSERT_TRUE(power_.afterDownload());
    EXPECT_EQ(touches(), (std::vector<std::string>{kLoggedMuteWait,
        kLoggedTxOff, kLoggedTxRead}));
    EXPECT_TRUE(onlyMuteClosed());
    EXPECT_EQ(power_.state(), OpticalState::Off);
}

// uses-cert: stamp GOLD 9D77-08C1-663C-631A
TEST_F(Optical, AfterADownloadADeafRegisterIsUnknownAndMuted)
{
    tx_.held = OutputPower::On;
    tx_.ignored = kTxAttempts;
    EXPECT_EQ(power_.afterDownload().error(), DspError::ReadbackMismatch);
    EXPECT_EQ(power_.state(), OpticalState::Unknown);
    EXPECT_TRUE(onlyMuteClosed());
}

// uses-cert: stamp GOLD 003B-B04F-BF4D-2897
TEST_F(Optical, AfterADownloadAFailedMuteStillDisables)
{
    tx_.held = OutputPower::On;
    bench_.chip.bus.failOnCall(1);
    EXPECT_EQ(power_.afterDownload().error(), DspError::Spi);
    EXPECT_EQ(tx_.held, OutputPower::Off);
    EXPECT_EQ(power_.state(), OpticalState::Off);
}

// uses-cert: stamp GOLD F5F3-66BB-9BD4-5A2B
TEST_F(Optical, AMuteThatFailsKeepsTheRegisterAsItWas)
{
    bench_.chip.bus.failOnCall(1);
    EXPECT_EQ(set(OutputPower::On).error(), DspError::Spi);
    EXPECT_EQ(bench_.chip.logged(kLoggedTxOn), 0);
    bench_.chip.bus.failOnCall(kTxMuteWrites);
    EXPECT_FALSE(set(OutputPower::Off));
    EXPECT_EQ(bench_.chip.logged(kLoggedTxOff), 0);
}

// uses-cert: stamp GOLD F240-ECD3-9DAC-E557
TEST_F(Optical, ARegisterThatCannotBeReadOrWrittenIsUnknown)
{
    tx_.failWrite = true;
    EXPECT_EQ(set(OutputPower::On).error(), DspError::Spi);
    EXPECT_EQ(power_.state(), OpticalState::Unknown);
    tx_.failWrite = false;
    ASSERT_TRUE(set(OutputPower::On));
    tx_.failRead = true;
    EXPECT_EQ(set(OutputPower::Off).error(), DspError::Spi);
    EXPECT_EQ(power_.state(), OpticalState::Unknown);
}

// uses-cert: stamp GOLD 56E7-33FB-2F95-0845
TEST_F(Optical, TheStepsOfASceneOpenTheMuteLast)
{
    dsp::mixer::InputStripWriter inputs{
        bench_.chip.safeload, bench_.chip.delay};
    dsp::mixer::scene::SceneStepPlayer player{
        {inputs, bench_.outputs, power_}};
    const auto off = radioScene();
    auto strip = off.output(MixerOutput::Toslink);
    strip.power = OutputPower::On;
    strip.mute = dsp::MuteState::Passing;
    const auto on = off.withOutput(MixerOutput::Toslink, strip).value();
    ASSERT_TRUE(player.play(off, flatSteps(off, on)));
    EXPECT_EQ(tx_.held, OutputPower::On);
    EXPECT_EQ(bench_.chip.loaded().back(),
              (Loaded{mute_.right, kWordPassing}));
}

}  // namespace
