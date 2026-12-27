// uses-cert: stamp-file GOLD 9EFD-9091-AB7D-0172
/// @file
/// Host tests of the reapplication of the saved profile, against the real
/// selector and the real DSP task on a fake chip. Also run under
/// ThreadSanitizer.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <stop_token>
#include <thread>
#include <variant>

#include "banded_profile.hpp"
#include "dsp/cell_read.hpp"
#include "dsp_ports/routed_source_adapter.hpp"
#include "dsp_ports/sound_profile_sink_adapter.hpp"
#include "dsp_ports/source_route_adapter.hpp"
#include "dsp_ports/stored_profile_adapter.hpp"
#include "dsp_ports_test_constants.hpp"
#include "fake_key_value_store.hpp"
#include "scripted_dsp.hpp"
#include "source_selector_fakes.hpp"
#include "svc/source_selector.hpp"
#include "task_bench.hpp"
#include "task_thread.hpp"

namespace {

namespace values = dsp_ports::test;
using api::PortFailure;
using Result = std::expected<void, PortFailure>;

/// A book holding that profile for the ESP32.
// uses-cert: stamp GOLD C990-DC9E-E489-4EDA
struct SavedBook {
    // uses-cert: stamp GOLD F998-B3BA-A8BD-C60C
    SavedBook()
    {
        EXPECT_TRUE(book.load());
        const core::Instant<core::ms> start{core::Delay<core::ms>{0}};
        EXPECT_TRUE(book.put(svc::ProfiledSource::Esp32,
                             values::bandedProfile(), start));
    }

    station_test::FakeKeyValueStore store;
    svc::ProfileBook book{store};
};

/// The adapter over the real selector, ports and task.
// uses-cert: stamp GOLD F18D-638B-4B8E-50D4
struct Rig : dsp::test::TaskBench {
    /// Reapplies while the task runs.
    // uses-cert: stamp GOLD 3561-95D7-E588-79B2
    Result reapply()
    {
        std::jthread dspTask{values::runTask, std::ref(task)};
        return adapter.reapply();
    }

    /// Takes the supply away and gives it back: the program is downloaded
    /// again. The fake keeps single cells across a download, so those the
    /// test reads are put back to what the program holds.
    // uses-cert: stamp GOLD 185B-8A6B-6C20-229D
    void reload()
    {
        board.power.switchOff();
        task.tick();
        preload(dsp::test::kInputRadioLeftCell, dsp::test::kUnityCell);
        preload(dsp::test::kInputEsp32LeftCell, dsp::test::kClosedInputWord);
        preload(dsp::test::kBeepPressedCellV6, dsp::test::kSilenceWord);
        board.power.switchOn();
        task.tick();
    }

    /// The word the chip holds in a cell.
    // uses-cert: stamp GOLD 3490-E19B-E634-413D
    std::int32_t held(std::uint16_t cell)
    {
        return dsp::readCellWord(board.bus, cell).value();
    }

    SavedBook saved;
    svc_test::FakeBoard others;
    svc::SourceSelector selector{others.ports(), svc::AudioSource::Esp32};
    dsp_ports::SourceRouteAdapter route{mailbox};
    dsp_ports::RoutedSourceAdapter routed{snapshot};
    dsp_ports::SoundProfileSinkAdapter sink{mailbox, snapshot};
    dsp_ports::StoredProfileAdapter adapter{
        {selector, route, routed, saved.book, sink, snapshot}};
};

/// The mailbox, the status and the adapters of the DSP ports over them.
// uses-cert: stamp GOLD 003C-833B-03C0-CF51
struct DspPortsOf {
    dsp::AudioMailbox mailbox;
    dsp::AudioSnapshot snapshot;
    dsp_ports::SourceRouteAdapter route{mailbox};
    dsp_ports::RoutedSourceAdapter routed{snapshot};
    dsp_ports::SoundProfileSinkAdapter sink{mailbox, snapshot};
};

/// The adapter over a status the test publishes and a scripted task.
// uses-cert: stamp GOLD AFF8-897B-6A1B-7411
struct ScriptRig {
    /// A running DSP with this input and this source chosen.
    // uses-cert: stamp GOLD C8B4-2C81-D4AF-1EA1
    explicit ScriptRig(dsp::SourceIndex input = dsp::SourceIndex::Radio,
                       svc::AudioSource chosen = svc::AudioSource::Esp32)
        : selector{others.ports(), chosen}
    {
        publish(dsp::DspState::Running, input);
    }

    // uses-cert: stamp GOLD 9FD7-2129-15E6-BC2D
    void publish(dsp::DspState state, dsp::SourceIndex input)
    {
        dsp::DspSnapshot status;
        status.state = state;
        status.audio = dsp::AudioSettings{};
        status.audio->source = input;
        dsp.snapshot.publish(status);
    }

    DspPortsOf dsp;
    SavedBook saved;
    svc_test::FakeBoard others;
    svc::SourceSelector selector;
    dsp_ports::StoredProfileAdapter adapter{
        {selector, dsp.route, dsp.routed, saved.book, dsp.sink,
         dsp.snapshot}};
};

}  // namespace

/// After a new download the saved sound and source are back, and the volume
/// cells and the volume port are left alone.
// uses-cert: stamp GOLD E329-3FFB-F501-8465
TEST(StoredProfile, RestoresSoundAndSourceButNotVolume)
{
    Rig rig;
    rig.task.tick();
    ASSERT_TRUE(rig.reapply());
    rig.reload();
    rig.preload(dsp::v6::kCellMasterVolLeft, values::kVolumeMarkLeft);
    rig.preload(dsp::v6::kCellMasterVolRight, values::kVolumeMarkRight);
    ASSERT_TRUE(rig.reapply());
    EXPECT_EQ(rig.held(dsp::test::kInputRadioLeftCell),
              dsp::test::kClosedInputWord);
    // The ESP32 is heard again, at its level under 0 dB.
    EXPECT_GT(rig.held(dsp::test::kInputEsp32LeftCell),
              dsp::test::kClosedInputWord);
    EXPECT_LT(rig.held(dsp::test::kInputEsp32LeftCell),
              dsp::test::kUnityCell);
    EXPECT_TRUE(
        rig.sound.features.desired().eq.at(values::kProfileBandStage));
    EXPECT_EQ(rig.held(dsp::v6::kCellMasterVolLeft), values::kVolumeMarkLeft);
    EXPECT_EQ(rig.held(dsp::v6::kCellMasterVolRight), values::kVolumeMarkRight);
    EXPECT_TRUE(rig.others.log_.empty());
}

/// A download ships the beep shut: with the beep chosen it is opened again.
// uses-cert: stamp GOLD DC56-6761-E704-60D1
TEST(StoredProfile, OpensTheBeepAgainAfterANewDownload)
{
    Rig rig;
    rig.task.tick();
    ASSERT_TRUE(rig.selector.select(svc::AudioSource::Beep));
    ASSERT_TRUE(rig.reapply());
    rig.reload();
    ASSERT_EQ(rig.held(dsp::test::kBeepPressedCellV6), dsp::test::kSilenceWord);
    ASSERT_TRUE(rig.reapply());
    EXPECT_EQ(rig.held(dsp::test::kBeepPressedCellV6), dsp::test::kUnityCell);
}

/// Without the supply nothing reaches the bus.
// uses-cert: stamp GOLD 925D-EE4A-CE36-C47F
TEST(StoredProfile, RefusesWithoutSupply)
{
    Rig rig;
    rig.task.tick();
    rig.board.power.switchOff();
    rig.task.tick();
    const auto before = rig.board.log.size();
    EXPECT_EQ(rig.reapply(), std::unexpected(PortFailure::AnalogOff));
    EXPECT_EQ(rig.board.log.size(), before);
}

/// Without a running DSP nothing is sent.
// uses-cert: stamp GOLD 354A-C610-526E-0199
TEST(StoredProfile, RefusesWhileNotRunning)
{
    for (const auto state : {dsp::DspState::Booting, dsp::DspState::Loading,
             dsp::DspState::Failed, dsp::DspState::Maintenance}) {
        ScriptRig rig;
        rig.publish(state, dsp::SourceIndex::Radio);
        EXPECT_EQ(rig.adapter.reapply(),
                  std::unexpected(PortFailure::NotBooted));
        EXPECT_FALSE(rig.dsp.mailbox.takeNext());
    }
}

/// A chip that has the source already is not routed again.
// uses-cert: stamp GOLD 8A03-22FE-6526-5BB4
TEST(StoredProfile, WritesOnlyTheSoundOfARoutedSource)
{
    ScriptRig rig{dsp::SourceIndex::Esp32};
    values::ScriptedDsp chip{rig.dsp.mailbox};
    ASSERT_TRUE(rig.adapter.reapply());
    const auto seen = chip.commands();
    ASSERT_EQ(seen.size(), 1U);
    EXPECT_TRUE(std::holds_alternative<dsp::ApplySourceSound>(seen.front()));
}

/// The beep has no saved sound.
// uses-cert: stamp GOLD F400-BE49-E52B-A3BE
TEST(StoredProfile, RoutesTheBeepWithoutSound)
{
    ScriptRig rig{dsp::SourceIndex::Radio, svc::AudioSource::Beep};
    values::ScriptedDsp chip{rig.dsp.mailbox};
    ASSERT_TRUE(rig.adapter.reapply());
    const auto seen = chip.commands();
    ASSERT_EQ(seen.size(), 1U);
    EXPECT_TRUE(std::holds_alternative<dsp::SetSourceIndex>(seen.front()));
}

/// A route that fails ends the call: no sound is written.
// uses-cert: stamp GOLD BFC3-B5FF-8197-88BC
TEST(StoredProfile, StopsAtARefusedRoute)
{
    for (const auto& [cause, failure] :
         {std::pair{dsp::DspError::NotPowered, PortFailure::AnalogOff},
          std::pair{dsp::DspError::Timeout, PortFailure::Unavailable},
          std::pair{dsp::DspError::Unhealthy, PortFailure::Unavailable},
          std::pair{dsp::DspError::HeldSleepFade,
                    PortFailure::HeldSleepFade}}) {
        ScriptRig rig;
        values::ScriptedDsp chip{rig.dsp.mailbox, std::unexpected(cause)};
        EXPECT_EQ(rig.adapter.reapply(), std::unexpected(failure));
        EXPECT_EQ(chip.commands().size(), 1U);
    }
}

/// The failure of the sound is told as the port asks.
// uses-cert: stamp GOLD AEC2-5113-AFC4-3795
TEST(StoredProfile, TellsWhyTheSoundWasNotWritten)
{
    for (const auto& [cause, failure] :
         {std::pair{dsp::DspError::NotPowered, PortFailure::AnalogOff},
          std::pair{dsp::DspError::CoreNotRunning, PortFailure::NotBooted},
          std::pair{dsp::DspError::Timeout, PortFailure::Timeout},
          std::pair{dsp::DspError::ReadbackMismatch,
                    PortFailure::Unavailable},
          std::pair{dsp::DspError::Unstable, PortFailure::Rejected}}) {
        ScriptRig rig{dsp::SourceIndex::Esp32};
        values::ScriptedDsp chip{rig.dsp.mailbox, std::unexpected(cause)};
        EXPECT_EQ(rig.adapter.reapply(), std::unexpected(failure));
    }
}

/// With no task to answer it gives up.
// uses-cert: stamp GOLD 3A13-B954-53DE-C636
TEST(StoredProfile, TimesOutWithoutATask)
{
    ScriptRig rig{dsp::SourceIndex::Esp32};
    EXPECT_EQ(rig.adapter.reapply(), std::unexpected(PortFailure::Timeout));
    EXPECT_FALSE(rig.dsp.mailbox.takeNext());
}

/// A change of source from another task does not interleave with it.
// uses-cert: stamp GOLD 8152-39CA-C7D7-031C
TEST(StoredProfile, RunsBesideChangesOfSource)
{
    Rig rig;
    rig.task.tick();
    std::jthread dspTask{values::runTask, std::ref(rig.task)};
    {
        std::jthread other{[&rig] {
            for (std::size_t i = 0; i < values::kConcurrentReapplies; ++i) {
                EXPECT_TRUE(rig.selector.select(svc::AudioSource::Fm));
                EXPECT_TRUE(rig.selector.select(svc::AudioSource::Esp32));
            }
        }};
        for (std::size_t i = 0; i < values::kConcurrentReapplies; ++i) {
            EXPECT_TRUE(rig.adapter.reapply());
        }
    }
    EXPECT_EQ(rig.selector.current(), svc::AudioSource::Esp32);
}

/// A sound held by the DSP task is told with its reason, as the routes
/// answer 409 sound_held, and not as an unavailable port.
// uses-cert: stamp GOLD 4BA6-B434-F461-3193
TEST(StoredProfile, TellsAHeldSoundWithItsReason)
{
    for (const auto& [cause, failure] :
         {std::pair{dsp::DspError::HeldStopping, PortFailure::HeldStopping},
          std::pair{dsp::DspError::HeldSleepFade, PortFailure::HeldSleepFade},
          std::pair{dsp::DspError::HeldDspDownload,
                    PortFailure::HeldDspDownload},
          std::pair{dsp::DspError::HeldOta, PortFailure::HeldOta},
          std::pair{dsp::DspError::HeldRestart, PortFailure::HeldRestart},
          std::pair{dsp::DspError::HeldStandby, PortFailure::HeldStandby}}) {
        ScriptRig rig{dsp::SourceIndex::Esp32};
        values::ScriptedDsp chip{rig.dsp.mailbox, std::unexpected(cause)};
        EXPECT_EQ(rig.adapter.reapply(), std::unexpected(failure));
    }
}
