// uses-cert: stamp-file GOLD 9057-C9A0-DA30-5902
/// @file
/// Host tests of the optical output across a restart, as after a firmware
/// update: the user's choice kept in the record comes back on the chip.

#include <gtest/gtest.h>

#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp_ports/active_sound_keeper.hpp"
#include "dsp_ports/stored_sound.hpp"
#include "instant_at.hpp"
#include "optical_bench.hpp"
#include "services/fake_key_value_store.hpp"
#include "sound_store_test_constants.hpp"

namespace {

using dsp::SourceIndex;
using dsp::mixer::FactoryScene;
using dsp::mixer::OutputPower;
using dsp::test::kTxPowerBit;
using sound_store_test::kStart;
using sound_store_test::kWriteDue;
using test_time::at;

/// The radio playing, the optical output wished as asked.
// uses-cert: stamp GOLD 6BEF-5883-DCDE-0024
dsp::PlayingSound radioWith(OutputPower optical)
{
    return {dsp::mixer::factoryScene(FactoryScene::Radio),
        dsp::mixer::SceneId{FactoryScene::Radio}, dsp::MixerInput::Radio,
        dsp::factoryCurve(dsp::FactoryPreset::Neutral),
        dsp::PresetId{dsp::FactoryPreset::Neutral}, {optical}};
}

/// The flash that outlives the restart.
// uses-cert: stamp GOLD 2BB1-E53A-8190-1475
struct Flash {
    /// Writes the sound as the running firmware does once it is quiet.
    // uses-cert: stamp GOLD 2446-4133-7014-CC6A
    void keep(OutputPower optical)
    {
        dsp_ports::ActiveSoundStore before{store};
        before.load();
        const auto written = store.state().writes;
        ASSERT_TRUE(before.take(
            dsp_ports::activeStateOf(radioWith(optical)), at(kStart)));
        before.tick(at(kWriteDue));
        ASSERT_EQ(store.state().writes, written + 1);
    }

    /// What the next start reads, with new stores over the same flash.
    // uses-cert: stamp GOLD 2773-E2B3-F7DD-6269
    dsp_ports::StartSound restart()
    {
        dsp_ports::ActiveSoundStore after{store};
        after.load();
        dsp_ports::SoundRecords records{store};
        return dsp_ports::startSound({after, records.scenes,
            records.presets, records.outputs, SourceIndex::Radio});
    }

    /// The records of the flash.
    station_test::FakeKeyValueStore store;
};

/// The task started on what the restart read, and the radio listened.
// uses-cert: stamp GOLD 8C16-ACB1-39F3-8B9F
void startOn(dsp::test::ReturnBench& bench, Flash& flash)
{
    const auto start = flash.restart();
    bench.sound.mixing.scenes.seed(start.sound);
    bench.listen();
    bench.task.tick();
}

}  // namespace

/// The user's on, kept, is on after the restart: pin powered, transmitter
/// enabled and the mute of the scene opened last.
// uses-cert: stamp GOLD 75ED-9B61-5C60-EF8D
TEST(OpticalRestart, AKeptOnIsOnAfterTheRestart)
{
    Flash flash;
    flash.keep(OutputPower::On);
    ASSERT_EQ(flash.restart().sound.optical, OutputPower::On);
    dsp::test::ReturnBench bench;
    startOn(bench, flash);
    ASSERT_FALSE(bench.powerWords().empty());
    EXPECT_NE(bench.powerWords().back() & kTxPowerBit, 0);
    EXPECT_EQ(bench.switchedOn(), 1);
    EXPECT_TRUE(bench.muteOpenedLast());
}

/// The user's off, kept over an on, leaves the pin low after the restart.
// uses-cert: stamp GOLD 3193-A8DD-E829-861D
TEST(OpticalRestart, AKeptOffStaysDarkAfterTheRestart)
{
    Flash flash;
    flash.keep(OutputPower::On);
    flash.keep(OutputPower::Off);
    dsp::test::ReturnBench bench;
    startOn(bench, flash);
    bench.idle();
    ASSERT_FALSE(bench.powerWords().empty());
    EXPECT_EQ(bench.powerWords().back() & kTxPowerBit, 0);
    EXPECT_EQ(bench.switchedOn(), 0);
}

/// Nothing kept: the factory sound leaves the pin low.
// uses-cert: stamp GOLD 933B-E25E-57FE-4DF2
TEST(OpticalRestart, WithNothingKeptItIsDark)
{
    Flash flash;
    dsp::test::ReturnBench bench;
    startOn(bench, flash);
    bench.idle();
    ASSERT_FALSE(bench.powerWords().empty());
    EXPECT_EQ(bench.powerWords().back() & kTxPowerBit, 0);
    EXPECT_EQ(bench.switchedOn(), 0);
}
