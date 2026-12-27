// uses-cert: stamp-file GOLD F7B0-ADDC-C0E6-28C4
/// @file
/// Host tests of the sound written on a new program: it opens no output,
/// and the radio is never heard unless it is the source listened.

#include <algorithm>

#include <gtest/gtest.h>

#include "chip_scene.hpp"
#include "desk_bench.hpp"
#include "desk_test_constants.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/speaker_correction.hpp"
#include "mixing_bench.hpp"
#include "sound_test_constants.hpp"
#include "strip_test_constants.hpp"

namespace {

using namespace dsp::test;
using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::SourceIndex;
using dsp::mixer::FactoryScene;
using dsp::mixer::OutputPower;

/// The desk of the scenes over a chip that just downloaded its program.
// uses-cert: stamp GOLD F241-7EC2-085F-B10B
struct RestoreBench : DeskBench {
    // uses-cert: stamp GOLD 16B8-858E-E5FD-D21B
    RestoreBench()
    {
        preload(chip.bus, dsp::mixer::factoryScene(FactoryScene::Radio));
    }

    /// The stored sound of a factory scene and the saved source.
    // uses-cert: stamp GOLD 529D-2FE3-F425-1E0A
    void seed(FactoryScene which, OutputPower optical, SourceIndex source)
    {
        mixing.scenes.seed({dsp::mixer::factoryScene(which), std::nullopt,
            dsp::factoryCurve(dsp::FactoryPreset::Neutral), std::nullopt,
            optical, source,
            {dsp::SpeakerCorrection::flat(MixerOutput::BtSpeaker),
             dsp::SpeakerCorrection::flat(MixerOutput::Toslink),
             dsp::SpeakerCorrection::flat(MixerOutput::Esp32)}});
    }

    /// Whether the words of the radio input only ever fell, to closed:
    /// the program ships it open, and it is ramped down.
    // uses-cert: stamp GOLD 7097-B337-8E9B-7B56
    bool radioOnlyClosed()
    {
        const auto written = words(kDeskRadioCell);
        return std::ranges::is_sorted(written, std::ranges::greater{})
            && (written.empty() || written.back() == kWordClosedGain);
    }

    /// The word the chip holds now on the left of the radio input.
    // uses-cert: stamp GOLD D0D9-30D0-EF0B-824C
    std::int32_t radioOnChip()
    {
        return dsp::readCellWord(chip.bus, kDeskRadioCell).value();
    }

    /// A new program: the chip holds the factory strips again.
    // uses-cert: stamp GOLD 2DE3-7B73-B798-BEBE
    void download()
    {
        preload(chip.bus, dsp::mixer::factoryScene(FactoryScene::Radio));
    }

    dsp::FeatureApplier features{banks};
    MixingBench mixing{{chip.safeload, chip.bus, chip.delay, desk, features,
                        banks, inputs}};
};

}  // namespace

// uses-cert: stamp GOLD 01C1-4B4F-C876-02B9
TEST(SoundRestore, TheFactorySoundIsAlreadyOnANewProgram)
{
    RestoreBench bench;
    ASSERT_TRUE(bench.mixing.scenes.restore());
    EXPECT_TRUE(bench.chip.log.empty());
}

// uses-cert: stamp GOLD CE4A-6281-4040-5446
TEST(SoundRestore, AStoredSourceOtherThanTheRadioNeverOpensTheRadio)
{
    RestoreBench bench;
    bench.seed(FactoryScene::Bluetooth, OutputPower::Off,
        SourceIndex::Bluetooth);
    ASSERT_TRUE(bench.mixing.scenes.restore());
    EXPECT_EQ(bench.held(MixerInput::Bluetooth), kWordPassing);
    ASSERT_TRUE(bench.mixing.scenes.listen(SourceIndex::Bluetooth));
    EXPECT_TRUE(bench.radioOnlyClosed());
    EXPECT_EQ(bench.held(MixerInput::Radio), kWordClosedGain);
}

/// The record is written late: the saved source can be newer than it.
// uses-cert: stamp GOLD BA5B-BE8C-E493-0C88
TEST(SoundRestore, ASceneWithoutTheSavedSourceGivesThatSourceAlone)
{
    RestoreBench bench;
    bench.seed(FactoryScene::Radio, OutputPower::Off,
        SourceIndex::Bluetooth);
    ASSERT_TRUE(bench.mixing.scenes.restore());
    EXPECT_EQ(bench.held(MixerInput::Radio), kWordClosedGain);
    EXPECT_EQ(bench.held(MixerInput::Bluetooth), kWordPassing);
    EXPECT_TRUE(bench.radioOnlyClosed());
}

// uses-cert: stamp GOLD 4C87-FB2B-A16B-DB0C
TEST(SoundRestore, TheOpticalOutputWaitsForAListenAndThenARetry)
{
    RestoreBench bench;
    bench.seed(FactoryScene::Radio, OutputPower::On, SourceIndex::Radio);
    ASSERT_TRUE(bench.mixing.scenes.restore());
    EXPECT_TRUE(bench.mixing.power.asked.empty());
    EXPECT_EQ(bench.mixing.scenes.playing().optical.wanted, OutputPower::On);
    ASSERT_TRUE(bench.mixing.scenes.listen(SourceIndex::Radio));
    EXPECT_TRUE(bench.mixing.power.asked.empty());
    bench.mixing.scenes.retryOptical();
    ASSERT_FALSE(bench.mixing.power.asked.empty());
    EXPECT_EQ(bench.mixing.power.asked.front(), OutputPower::On);
    EXPECT_EQ(bench.mixing.scenes.playing()
                  .scene.output(MixerOutput::Toslink).power,
        OutputPower::On);
}

// uses-cert: stamp GOLD 30AD-A836-B735-A72A
TEST(SoundRestore, ARefusedOpticalOutputStaysOffAndIsToldSo)
{
    RestoreBench bench;
    bench.seed(FactoryScene::Radio, OutputPower::On, SourceIndex::Radio);
    ASSERT_TRUE(bench.mixing.scenes.restore());
    bench.mixing.power.refusal = dsp::DspError::HeldOta;
    ASSERT_TRUE(bench.mixing.scenes.listen(SourceIndex::Radio));
    bench.mixing.scenes.retryOptical();
    EXPECT_EQ(bench.mixing.scenes.playing()
                  .scene.output(MixerOutput::Toslink).power,
        OutputPower::Off);
}

// uses-cert: stamp GOLD 5BEE-F301-A20A-46E7
TEST(SoundRestore, ANewProgramGetsTheSameInputsAgain)
{
    RestoreBench bench;
    ASSERT_TRUE(bench.mixing.scenes.listen(SourceIndex::Bluetooth));
    preload(bench.chip.bus,
        dsp::mixer::factoryScene(FactoryScene::Radio));
    ASSERT_TRUE(bench.mixing.scenes.restore());
    EXPECT_EQ(bench.held(MixerInput::Radio), kWordClosedGain);
    EXPECT_EQ(bench.held(MixerInput::Bluetooth), kWordPassing);
}

/// While the optical output waits, the strips show it off and the scene
/// keeps its name.
// uses-cert: stamp GOLD F34C-1F47-0B66-0479
TEST(SoundRestore, ASceneStaysNamedWhileTheOpticalOutputWaits)
{
    RestoreBench bench;
    bench.mixing.scenes.seed({dsp::mixer::factoryScene(FactoryScene::Radio),
        dsp::mixer::SceneId{FactoryScene::Radio},
        dsp::factoryCurve(dsp::FactoryPreset::Neutral), std::nullopt,
        OutputPower::On, SourceIndex::Radio,
        {dsp::SpeakerCorrection::flat(MixerOutput::BtSpeaker),
         dsp::SpeakerCorrection::flat(MixerOutput::Toslink),
         dsp::SpeakerCorrection::flat(MixerOutput::Esp32)}});
    ASSERT_TRUE(bench.mixing.scenes.restore());
    EXPECT_EQ(bench.mixing.scenes.playing().named,
        dsp::mixer::SceneId{FactoryScene::Radio});
}

/// The level given to the radio is on the new program too.
// uses-cert: stamp GOLD 7B5C-A712-C25D-0989
TEST(SoundRestore, ANewProgramGetsTheRadioAtTheLevelItWasGiven)
{
    RestoreBench bench;
    ASSERT_TRUE(bench.desk.trim(
        {dsp::TrimInput::Radio, *dsp::TrimGain::make(kDeskTrimDb)}));
    bench.download();
    ASSERT_TRUE(bench.mixing.scenes.restore());
    EXPECT_EQ(bench.radioOnChip(), kWordDeskTrim);
}

/// The radio not heard at the download stays closed, and comes back at its
/// level when it is listened again.
// uses-cert: stamp GOLD A56F-E1B6-28D2-A3BD
TEST(SoundRestore, TheRadioKeepsItsLevelForWhenItIsListenedAgain)
{
    RestoreBench bench;
    ASSERT_TRUE(bench.desk.trim(
        {dsp::TrimInput::Radio, *dsp::TrimGain::make(kDeskTrimDb)}));
    ASSERT_TRUE(bench.mixing.scenes.listen(SourceIndex::Bluetooth));
    bench.download();
    ASSERT_TRUE(bench.mixing.scenes.restore());
    EXPECT_EQ(bench.radioOnChip(), kWordClosedGain);
    ASSERT_TRUE(bench.mixing.scenes.listen(SourceIndex::Radio));
    EXPECT_EQ(bench.radioOnChip(), kWordDeskTrim);
}

namespace {

/// The stored sound wants the optical output; a source was listened, so
/// the outputs are open; then a new program arrives.
// uses-cert: stamp GOLD 9770-156D-4E86-2D7D
void relisten(RestoreBench& bench, OutputPower optical)
{
    bench.seed(FactoryScene::Radio, optical, SourceIndex::Radio);
    static_cast<void>(bench.mixing.scenes.restore());
    static_cast<void>(bench.mixing.scenes.listen(SourceIndex::Radio));
    bench.mixing.scenes.retryOptical();
    bench.mixing.power.asked.clear();
    bench.download();
}

/// The power the optical output plays with.
// uses-cert: stamp GOLD 3F87-50E9-0C43-C33C
OutputPower opticalPower(const RestoreBench& bench)
{
    return bench.mixing.scenes.playing()
        .scene.output(MixerOutput::Toslink).power;
}

}  // namespace

/// Outputs already open: the new program gets the optical output at the
/// next retry, never within the restore.
// uses-cert: stamp GOLD 8525-2738-073D-D7DB
TEST(SoundRestore, ANewProgramGetsTheWantedOpticalOutputAtTheNextRetry)
{
    RestoreBench bench;
    relisten(bench, OutputPower::On);
    ASSERT_TRUE(bench.mixing.scenes.restore());
    EXPECT_TRUE(bench.mixing.power.asked.empty());
    bench.mixing.scenes.retryOptical();
    ASSERT_FALSE(bench.mixing.power.asked.empty());
    EXPECT_EQ(std::ranges::count(bench.mixing.power.asked, OutputPower::Off),
              0);
    EXPECT_EQ(opticalPower(bench), OutputPower::On);
    EXPECT_FALSE(bench.mixing.scenes.playing().optical.refused);
}

// uses-cert: stamp GOLD 30D6-9DB6-5ADB-59AA
TEST(SoundRestore, AnUnwantedOpticalOutputIsNeverSwitchedOn)
{
    RestoreBench bench;
    relisten(bench, OutputPower::Off);
    ASSERT_TRUE(bench.mixing.scenes.restore());
    bench.mixing.scenes.retryOptical();
    ASSERT_TRUE(bench.mixing.scenes.listen(SourceIndex::Radio));
    EXPECT_TRUE(bench.mixing.power.asked.empty());
    EXPECT_EQ(opticalPower(bench), OutputPower::Off);
}

/// With the analog section off the outputs are closed again: the next
/// program waits for a source to be listened.
// uses-cert: stamp GOLD 1501-07FE-A47F-B850
TEST(SoundRestore, ClosedOutputsMakeTheOpticalOutputWaitAgain)
{
    RestoreBench bench;
    relisten(bench, OutputPower::On);
    bench.mixing.scenes.outputsClosed();
    ASSERT_TRUE(bench.mixing.scenes.restore());
    bench.mixing.scenes.retryOptical();
    EXPECT_TRUE(bench.mixing.power.asked.empty());
    EXPECT_EQ(opticalPower(bench), OutputPower::Off);
}

/// A refusal that passes is tried again once it has.
// uses-cert: stamp GOLD B6E3-7874-E11B-897C
TEST(SoundRestore, ARefusedOpticalOutputIsReportedAndTriedAgain)
{
    RestoreBench bench;
    relisten(bench, OutputPower::On);
    bench.mixing.power.refusal = dsp::DspError::Busy;
    ASSERT_TRUE(bench.mixing.scenes.restore());
    bench.mixing.scenes.retryOptical();
    EXPECT_EQ(opticalPower(bench), OutputPower::Off);
    EXPECT_TRUE(bench.mixing.scenes.playing().optical.refused);
    bench.mixing.power.refusal.reset();
    bench.mixing.scenes.retryOptical();
    EXPECT_EQ(opticalPower(bench), OutputPower::On);
    EXPECT_FALSE(bench.mixing.scenes.playing().optical.refused);
}

/// A transmitter that does not confirm is not hammered at every tick: the
/// next source listened asks it again.
// uses-cert: stamp GOLD 8CD8-D8EF-E58E-2B38
TEST(SoundRestore, AnOpticalOutputThatFailsWaitsForTheNextSource)
{
    RestoreBench bench;
    relisten(bench, OutputPower::On);
    bench.mixing.power.refusal = dsp::DspError::ReadbackMismatch;
    ASSERT_TRUE(bench.mixing.scenes.restore());
    bench.mixing.scenes.retryOptical();
    bench.mixing.scenes.retryOptical();
    EXPECT_EQ(bench.mixing.power.asked.size(), 1);
    EXPECT_TRUE(bench.mixing.scenes.playing().optical.refused);
    ASSERT_TRUE(bench.mixing.scenes.listen(SourceIndex::Radio));
    bench.mixing.scenes.retryOptical();
    EXPECT_EQ(bench.mixing.power.asked.size(), 2);
}
