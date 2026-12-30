// uses-cert: stamp-file GOLD 52E8-ADCD-F3D2-0489
/// @file
/// The DSP task whose desk switches the real optical output on the fake
/// chip, shared by the host tests of its return after a start or a download.
#pragma once

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <utility>
#include <vector>

#include "dsp/chip_toslink_conditions.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/ramped_speaker_level.hpp"
#include "dsp/strip_start_setup.hpp"
#include "dsp/strip_writer_constants.hpp"
#include "dsp/toslink_enable_register.hpp"
#include "dsp/toslink_pin_register.hpp"
#include "safeload_log.hpp"
#include "strip_test_constants.hpp"
#include "task_bench.hpp"
#include "toslink_test_constants.hpp"

namespace dsp::test {

/// The cells of the optical mute.
inline const dsp::StereoCells kOpticalMute =
    dsp::mixer::kOutputMuteCellsV6[1];

/// The task whose desk switches the real transmitter on the fake chip.
// uses-cert: stamp GOLD 7DAA-A8D1-2B76-4296
struct ReturnBench : TaskBench {
    /// Hands the real switch to the desk of the task, and the start of the
    /// strips to the service, as the composition of the firmware does.
    // uses-cert: stamp GOLD BE21-059F-16C6-F774
    ReturnBench()
    {
        sound.mixing.power.real = &toslink;
        start.chosen = &strips;
    }

    /// The stored sound, before the task starts.
    // uses-cert: stamp GOLD C9A9-15E4-2F0D-303B
    void seed(dsp::mixer::OutputPower optical)
    {
        seedScene(dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio),
                  optical);
    }

    /// The stored sound with that scene, before the task starts.
    // uses-cert: stamp GOLD C345-0C95-2937-5CA1
    void seedScene(const dsp::mixer::MixScene& scene,
                   dsp::mixer::OutputPower optical)
    {
        sound.mixing.scenes.seed({scene, std::nullopt,
            dsp::factoryCurve(dsp::FactoryPreset::Neutral), std::nullopt,
            optical, dsp::SourceIndex::Radio,
            {dsp::SpeakerCorrection::flat(dsp::MixerOutput::BtSpeaker),
             dsp::SpeakerCorrection::flat(dsp::MixerOutput::Toslink),
             dsp::SpeakerCorrection::flat(dsp::MixerOutput::Esp32)}});
    }

    /// Starts the program and listens the radio.
    // uses-cert: stamp GOLD 6BC4-342B-3EF1-1ED1
    void listen()
    {
        task.tick();
        ASSERT_TRUE(served(dsp::SetSourceIndex{dsp::SourceIndex::Radio}));
    }

    /// A wished output that is on.
    // uses-cert: stamp GOLD 8936-1F80-B106-B046
    void lit()
    {
        seed(dsp::mixer::OutputPower::On);
        listen();
        task.tick();
        ASSERT_EQ(switchedOn(), 1);
    }

    /// Downloads the program again, the supply staying on; the reset
    /// leaves the transmitter off.
    // uses-cert: stamp GOLD 95AA-3DC1-C957-06DF
    void download()
    {
        ASSERT_TRUE(service.beginMaintenance());
        task.tick();
        service.endMaintenance();
        preload(kTxEnableAddress, 0);
        task.tick();
    }

    /// Ticks while nothing is to happen.
    // uses-cert: stamp GOLD 9FC8-D6BF-E1DD-CB15
    void idle()
    {
        for (std::size_t at = 0; at < kTxQuietTicks; ++at) {
            task.tick();
        }
    }

    /// Writes that switched the transmitter on.
    // uses-cert: stamp GOLD 5247-B294-4D50-C5FD
    [[nodiscard]] std::size_t switchedOn() const
    {
        return static_cast<std::size_t>(std::ranges::count_if(
            board.bus.writes(), [](const dsp::fakes::BusWrite& write) {
                return write.address == kTxEnableAddress
                    && std::ranges::equal(write.data, kTxEnabledBytes);
            }));
    }

    /// The words written to POWER_ENABLE1, by the download and by the
    /// switch, in order.
    // uses-cert: stamp GOLD EB69-9D82-649C-BF69
    [[nodiscard]] std::vector<std::uint16_t> powerWords() const
    {
        std::vector<std::uint16_t> words;
        for (const dsp::fakes::BusWrite& write : board.bus.writes()) {
            if (write.address == kTxPowerAddress) {
                words.push_back(static_cast<std::uint16_t>(
                    (write.data.front() << dsp::kByteBits)
                    | write.data.back()));
            }
        }
        return words;
    }

    /// The last word the optical mute was given.
    // uses-cert: stamp GOLD 6358-08DF-0A8B-47BF
    [[nodiscard]] std::int32_t muteWord() const
    {
        return wordsOf(board.bus, kOpticalMute.right).back();
    }

    /// Whether the last cell loaded opened the optical mute.
    // uses-cert: stamp GOLD E059-507A-A6BE-CCC3
    [[nodiscard]] bool muteOpenedLast() const
    {
        return loadedCells(board.bus).back()
            == Loaded{kOpticalMute.right, dsp::kMuteOpen};
    }

    /// The user's change of one thing of the optical output.
    // uses-cert: stamp GOLD 73A1-1AAE-B9C0-B2B5
    std::expected<void, dsp::DspError> edit(
        dsp::mixer::scene::SceneChange change)
    {
        return served(dsp::mixer::MixCommand{
            dsp::mixer::EditScene{{std::move(change)}}});
    }

    /// The speaker volume over the controls of the task.
    dsp::RampedSpeakerLevel speaker{controls};
    /// Writer of the output strips.
    dsp::mixer::OutputStripWriter outputs{
        {sound.writers.safeload, board.delay, speaker}};
    /// When the transmitter may be touched.
    dsp::ChipToslinkConditions conditions{board.power, parts.probe, update};
    /// SPDIF_TX_EN on the fake chip.
    dsp::mixer::ToslinkEnableRegister transmitter{parts.registers};
    /// TX_PWR on the fake chip.
    dsp::mixer::ToslinkPinRegister pin{parts.registers};
    /// The switch under test.
    dsp::mixer::ToslinkPower toslink{
        {transmitter, pin, conditions, outputs}};
    /// The strips and the optical output off after each download, then the
    /// sound of the bench.
    dsp::StripStartSetup strips{sound.startup, outputs, toslink};
};

}  // namespace dsp::test
