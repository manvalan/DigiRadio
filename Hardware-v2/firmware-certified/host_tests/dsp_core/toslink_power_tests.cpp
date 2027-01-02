// uses-cert: stamp-file GOLD 3534-70FA-B3E7-0049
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

/// What a fake register writes in the chip's log.
// uses-cert: stamp GOLD DEBB-A90A-311B-FAC2
struct LoggedNames {
    const char* read;
    const char* on;
    const char* off;
};

/// A register of the transmitter that logs into the chip's log.
// uses-cert: stamp GOLD 69B8-408E-F689-6670
template <typename Port>
class FakeSwitch : public Port {
public:
    // uses-cert: stamp GOLD 415E-7C93-AEC6-5D45
    FakeSwitch(dsp::fakes::CallLog& log, LoggedNames names)
        : log_(log), names_(names) {}

    // uses-cert: stamp GOLD C10D-ECFB-18A0-0DC9
    std::expected<OutputPower, DspError> read() override
    {
        log_.emplace_back(names_.read);
        if (failRead) {
            return std::unexpected(DspError::Spi);
        }
        return held;
    }

    // uses-cert: stamp GOLD F002-989F-9A79-8C3E
    std::expected<void, DspError> write(OutputPower power) override
    {
        log_.emplace_back(power == OutputPower::On ? names_.on : names_.off);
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
    LoggedNames names_;
};

using FakeTxRegister = FakeSwitch<dsp::mixer::IToslinkEnableRegister>;
using FakePinRegister = FakeSwitch<dsp::mixer::IToslinkPinRegister>;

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
// uses-cert: stamp GOLD C7A0-3AB6-A3E3-6781
struct OpticalBench {
    StripChip chip;
    FakeSpeakerLevel speaker;
    FakeTxRegister tx{chip.log, {kLoggedTxRead, kLoggedTxOn, kLoggedTxOff}};
    FakePinRegister pin{chip.log,
                        {kLoggedPwrRead, kLoggedPwrOn, kLoggedPwrOff}};
    FakeConditions conditions;
    dsp::mixer::OutputStripWriter outputs{
        {chip.safeload, chip.delay, speaker}};
    dsp::mixer::ToslinkPower power{{tx, pin, conditions, outputs}};
};

// uses-cert: stamp GOLD E45A-A47F-8AD9-0E04
class Optical : public ::testing::Test {
protected:
    OpticalBench bench_;
    FakeTxRegister& tx_ = bench_.tx;
    FakePinRegister& pin_ = bench_.pin;
    dsp::mixer::ToslinkPower& power_ = bench_.power;
    const dsp::StereoCells mute_ = dsp::mixer::kOutputMuteCellsV6[1];

    // uses-cert: stamp GOLD 0FC7-5F7F-90BB-A859
    std::expected<void, DspError> set(OutputPower wanted)
    {
        return power_.set(MixerOutput::Toslink, wanted);
    }

    /// Both registers held as asked.
    // uses-cert: stamp GOLD 4C74-56E4-D2C6-645B
    void hold(OutputPower power)
    {
        tx_.held = power;
        pin_.held = power;
    }

    /// The registers and the mute in the order they were touched.
    // uses-cert: stamp GOLD 45F2-BF33-3D5D-D7BD
    std::vector<std::string> touches()
    {
        std::vector<std::string> seen;
        for (const std::string& entry : bench_.chip.log) {
            if (entry.starts_with("txen.") || entry.starts_with("txpwr.")
                || entry == kLoggedMuteWait) {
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

/// On powers the pin, then enables the transmitter; the mute stays closed
/// for the scene to open.
// uses-cert: stamp GOLD 4AE3-2F7C-96CB-2C85
TEST_F(Optical, OnPowersThePinThenEnablesAndTheMuteStaysClosed)
{
    ASSERT_TRUE(set(OutputPower::On));
    EXPECT_EQ(touches(), (std::vector<std::string>{kLoggedPwrRead,
        kLoggedTxRead, kLoggedMuteWait, kLoggedPwrOn, kLoggedPwrRead,
        kLoggedTxOn, kLoggedTxRead}));
    EXPECT_TRUE(onlyMuteClosed());
    EXPECT_EQ(power_.state(), OpticalState::On);
}

/// Off mutes, disables the transmitter, then lets its pin fall.
// uses-cert: stamp GOLD 5F55-9F9C-5AAD-6BA8
TEST_F(Optical, OffMutesThenDisablesThenUnpowers)
{
    hold(OutputPower::On);
    ASSERT_TRUE(set(OutputPower::Off));
    EXPECT_EQ(touches(), (std::vector<std::string>{kLoggedMuteWait,
        kLoggedPwrRead, kLoggedTxRead, kLoggedTxOff, kLoggedTxRead,
        kLoggedPwrOff, kLoggedPwrRead}));
    EXPECT_TRUE(onlyMuteClosed());
    EXPECT_EQ(power_.state(), OpticalState::Off);
}

// uses-cert: stamp GOLD 21B4-7EE6-0B96-D73D
TEST_F(Optical, AnOutputAlreadyOnIsOnlyRead)
{
    hold(OutputPower::On);
    ASSERT_TRUE(set(OutputPower::On));
    EXPECT_EQ(bench_.chip.log,
              (dsp::fakes::CallLog{kLoggedPwrRead, kLoggedTxRead}));
    EXPECT_EQ(power_.state(), OpticalState::On);
}

// uses-cert: stamp GOLD E006-C34C-EA53-71F6
TEST_F(Optical, AnOutputAlreadyOffIsMutedAndNotWritten)
{
    ASSERT_TRUE(set(OutputPower::Off));
    EXPECT_EQ(touches(), (std::vector<std::string>{kLoggedMuteWait,
        kLoggedPwrRead, kLoggedTxRead}));
    EXPECT_EQ(power_.state(), OpticalState::Off);
}

/// Enabled but unpowered, as the old off left it: on powers it.
// uses-cert: stamp GOLD DB62-BBC7-D153-B20C
TEST_F(Optical, AnEnabledButUnpoweredOutputIsSwitchedOn)
{
    tx_.held = OutputPower::On;
    ASSERT_TRUE(set(OutputPower::On));
    EXPECT_EQ(pin_.held, OutputPower::On);
    EXPECT_EQ(bench_.chip.logged(kLoggedPwrOn), 1);
    EXPECT_EQ(power_.state(), OpticalState::On);
}

/// Powered but disabled, as a download leaves it: off unpowers it.
// uses-cert: stamp GOLD 3D9F-DF52-75FD-446E
TEST_F(Optical, APoweredButDisabledOutputIsSwitchedOff)
{
    pin_.held = OutputPower::On;
    ASSERT_TRUE(set(OutputPower::Off));
    EXPECT_EQ(pin_.held, OutputPower::Off);
    EXPECT_EQ(power_.state(), OpticalState::Off);
}

// uses-cert: stamp GOLD 1A44-D0BE-1451-7D35
TEST_F(Optical, AWriteThatDoesNotTakeIsTriedOnceMore)
{
    tx_.ignored = 1;
    pin_.ignored = 1;
    ASSERT_TRUE(set(OutputPower::On));
    EXPECT_EQ(bench_.chip.logged(kLoggedTxOn), kTxAttempts);
    EXPECT_EQ(bench_.chip.logged(kLoggedPwrOn), kTxAttempts);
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

/// A pin that does not confirm is never followed by the enable.
// uses-cert: stamp GOLD 9365-CEF3-34E8-812C
TEST_F(Optical, APinThatDoesNotConfirmIsUnknownAndNeverEnabled)
{
    pin_.ignored = kTxAttempts;
    EXPECT_EQ(set(OutputPower::On).error(), DspError::ReadbackMismatch);
    EXPECT_EQ(bench_.chip.logged(kLoggedPwrOn), kTxAttempts);
    EXPECT_EQ(bench_.chip.logged(kLoggedTxOn), 0);
    EXPECT_EQ(power_.state(), OpticalState::Unknown);
    EXPECT_TRUE(onlyMuteClosed());
}

// uses-cert: stamp GOLD 2429-DAFC-51D0-321F
TEST_F(Optical, APinThatStaysPoweredLeavesItUnknown)
{
    hold(OutputPower::On);
    pin_.ignored = kTxAttempts;
    EXPECT_EQ(set(OutputPower::Off).error(), DspError::ReadbackMismatch);
    EXPECT_EQ(tx_.held, OutputPower::Off);
    EXPECT_EQ(power_.state(), OpticalState::Unknown);
}

/// Off still lets the pin fall when the enable cannot be written.
// uses-cert: stamp GOLD E5EC-2CD5-0E63-6654
TEST_F(Optical, OffUnpowersEvenWhenTheEnableFails)
{
    hold(OutputPower::On);
    tx_.failWrite = true;
    EXPECT_EQ(set(OutputPower::Off).error(), DspError::Spi);
    EXPECT_EQ(pin_.held, OutputPower::Off);
    EXPECT_EQ(power_.state(), OpticalState::Unknown);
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

/// The download powers the transmitter: both registers are written off.
// uses-cert: stamp GOLD CA3B-5B7B-463B-6E39
TEST_F(Optical, AfterADownloadBothAreWrittenOffEvenIfTheyReadOff)
{
    bench_.conditions.why = ToslinkRefusal::Download;
    ASSERT_TRUE(power_.afterDownload());
    EXPECT_EQ(touches(), (std::vector<std::string>{kLoggedMuteWait,
        kLoggedTxOff, kLoggedTxRead, kLoggedPwrOff, kLoggedPwrRead}));
    EXPECT_TRUE(onlyMuteClosed());
    EXPECT_EQ(power_.state(), OpticalState::Off);
}

// uses-cert: stamp GOLD 09FD-E01E-86DE-960B
TEST_F(Optical, AfterADownloadADeafRegisterIsUnknownAndMuted)
{
    hold(OutputPower::On);
    tx_.ignored = kTxAttempts;
    EXPECT_EQ(power_.afterDownload().error(), DspError::ReadbackMismatch);
    EXPECT_EQ(pin_.held, OutputPower::Off);
    EXPECT_EQ(power_.state(), OpticalState::Unknown);
    EXPECT_TRUE(onlyMuteClosed());
}

// uses-cert: stamp GOLD A185-097C-882A-2336
TEST_F(Optical, AfterADownloadADeafPinIsUnknownAndMuted)
{
    hold(OutputPower::On);
    pin_.ignored = kTxAttempts;
    EXPECT_EQ(power_.afterDownload().error(), DspError::ReadbackMismatch);
    EXPECT_EQ(tx_.held, OutputPower::Off);
    EXPECT_EQ(power_.state(), OpticalState::Unknown);
    EXPECT_TRUE(onlyMuteClosed());
}

// uses-cert: stamp GOLD A4C2-C251-659A-468C
TEST_F(Optical, AfterADownloadAFailedMuteStillDisables)
{
    hold(OutputPower::On);
    bench_.chip.bus.failOnCall(1);
    EXPECT_EQ(power_.afterDownload().error(), DspError::Spi);
    EXPECT_EQ(tx_.held, OutputPower::Off);
    EXPECT_EQ(pin_.held, OutputPower::Off);
    EXPECT_EQ(power_.state(), OpticalState::Off);
}

// uses-cert: stamp GOLD D1A9-DC5A-9032-7538
TEST_F(Optical, AMuteThatFailsKeepsTheRegistersAsTheyWere)
{
    bench_.chip.bus.failOnCall(1);
    EXPECT_EQ(set(OutputPower::On).error(), DspError::Spi);
    EXPECT_EQ(bench_.chip.logged(kLoggedTxOn), 0);
    EXPECT_EQ(bench_.chip.logged(kLoggedPwrOn), 0);
    bench_.chip.bus.failOnCall(kTxMuteWrites);
    EXPECT_FALSE(set(OutputPower::Off));
    EXPECT_EQ(bench_.chip.logged(kLoggedTxOff), 0);
    EXPECT_EQ(bench_.chip.logged(kLoggedPwrOff), 0);
}

// uses-cert: stamp GOLD ED1E-C118-FBC2-6AF2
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
    tx_.failRead = false;
    pin_.failRead = true;
    EXPECT_EQ(set(OutputPower::On).error(), DspError::Spi);
    EXPECT_EQ(power_.state(), OpticalState::Unknown);
}

// uses-cert: stamp GOLD B8A9-0280-C004-E173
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
    EXPECT_EQ(pin_.held, OutputPower::On);
    EXPECT_EQ(bench_.chip.loaded().back(),
              (Loaded{mute_.right, kWordPassing}));
}

}  // namespace
