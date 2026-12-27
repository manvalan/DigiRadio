// uses-cert: stamp-file GOLD 3091-5F68-C1AB-CFFB
/// @file
/// Host tests of the inputs a scene may open, under the rule of the sources.

#include <gtest/gtest.h>

#include <vector>

#include "dsp/factory_scenes.hpp"
#include "dsp_ports/selectable_inputs.hpp"
#include "scripted_dsp.hpp"
#include "sound_desk_bench.hpp"

namespace {

using api::SoundRefusal;
using dsp::MixerInput;
using dsp::mixer::InputAvailability;
using dsp_ports::SelectableInputs;
using dsp_ports::test::ScriptedDsp;
using dsp_ports::test::SoundDeskBench;
namespace mix = dsp::mixer;

const svc::RoleSelectability kReceiving{svc::BluetoothRole::Sink};
const mix::SceneId kPhone{mix::FactoryScene::Bluetooth};

/// A request that opens the Bluetooth input.
// uses-cert: stamp GOLD EF1D-BDD8-165A-AE55
std::vector<mix::scene::SceneChange> openBluetooth()
{
    return {mix::scene::SetInputLevel{MixerInput::Bluetooth,
        mix::factoryScene(mix::FactoryScene::Bluetooth)
            .input(MixerInput::Bluetooth)
            .level}};
}

/// A request that only closes it.
// uses-cert: stamp GOLD D362-E42E-5EE3-0DD1
std::vector<mix::scene::SceneChange> muteBluetooth()
{
    return {mix::scene::SetInputMute{
        MixerInput::Bluetooth, dsp::MuteState::Muted}};
}

}  // namespace

// uses-cert: stamp GOLD 092C-170F-B6D6-0F40
TEST(SelectableInputs, OnlyTheBluetoothInputFollowsTheRole)
{
    const SelectableInputs sending{svc::kRoleSelectability};
    const SelectableInputs receiving{kReceiving};
    EXPECT_EQ(sending.of(MixerInput::Bluetooth),
              InputAvailability::Unavailable);
    EXPECT_EQ(sending.of(MixerInput::Radio), InputAvailability::Available);
    EXPECT_EQ(sending.of(MixerInput::Esp32), InputAvailability::Available);
    EXPECT_EQ(receiving.of(MixerInput::Bluetooth),
              InputAvailability::Available);
}

// uses-cert: stamp GOLD 147D-A43C-E291-B9D6
TEST(SceneMixerAdapterInputs, TheSendingModuleRefusesThePhoneScene)
{
    SoundDeskBench bench;
    bench.run();
    ScriptedDsp chip{bench.side.mailbox};
    const auto answered = bench.mixer.recall(kPhone);
    ASSERT_FALSE(answered);
    EXPECT_EQ(answered.error(), SoundRefusal::BluetoothUnavailable);
    EXPECT_TRUE(chip.commands().empty());
}

// uses-cert: stamp GOLD 19CD-D4E2-B4A5-2D26
TEST(SceneMixerAdapterInputs, AReceivingModuleTakesThePhoneScene)
{
    SoundDeskBench bench;
    bench.run();
    const SelectableInputs receiving{kReceiving};
    dsp_ports::SceneMixerAdapter mixer{
        {bench.side.link, bench.speaker, bench.records.scenes, receiving}};
    ScriptedDsp chip{bench.side.mailbox};
    EXPECT_TRUE(mixer.recall(kPhone));
    EXPECT_EQ(chip.commands().size(), 1U);
}

// uses-cert: stamp GOLD 5BDF-2327-E12F-B706
TEST(SceneMixerAdapterInputs, AnEditThatOpensBluetoothMovesNothing)
{
    SoundDeskBench bench;
    bench.run();
    ScriptedDsp chip{bench.side.mailbox};
    const auto answered = bench.mixer.apply(openBluetooth());
    ASSERT_FALSE(answered);
    EXPECT_EQ(answered.error(), SoundRefusal::BluetoothUnavailable);
    EXPECT_TRUE(bench.speaker.asked.empty());
    EXPECT_TRUE(chip.commands().empty());
}

// uses-cert: stamp GOLD 4349-453A-01D7-CCD5
TEST(SceneMixerAdapterInputs, AnEditThatOnlyClosesBluetoothIsMade)
{
    SoundDeskBench bench;
    bench.run();
    ScriptedDsp chip{bench.side.mailbox};
    EXPECT_TRUE(bench.mixer.apply(muteBluetooth()));
    EXPECT_EQ(chip.commands().size(), 1U);
}
