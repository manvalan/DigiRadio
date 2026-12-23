// uses-cert: stamp-file GOLD 7809-2AF9-83AA-6C4D
/// @file
/// Host tests of the reapplication of the saved profile, against the real
/// selector and the real DSP task on a fake chip. Also run under
/// ThreadSanitizer.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <stop_token>
#include <thread>
#include <utility>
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
// uses-cert: stamp GOLD 1B7C-EF5A-AFA0-55AC
struct SavedBook {
    // uses-cert: stamp GOLD 858B-C426-D56E-B025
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
// uses-cert: stamp GOLD 32B2-77BC-7DE3-4265
struct Rig : dsp::test::TaskBench {
    /// Reapplies while the task runs.
    // uses-cert: stamp GOLD 66F1-01BA-7A2B-6760
    Result reapply()
    {
        std::jthread dspTask{values::runTask, std::ref(task)};
        return adapter.reapply();
    }

    /// Takes the supply away and gives it back: the program is downloaded
    /// again. The fake keeps single cells across a download, so those the
    /// test reads are put back to what the program holds.
    // uses-cert: stamp GOLD 02C2-24C3-232A-4E76
    void reload()
    {
        board.power.switchOff();
        task.tick();
        preload(values::kTrimEsp32LeftCell, dsp::test::kUnityCell);
        preload(dsp::kCellSourceSelectIndex, 0);
        preload(dsp::test::kBeepPressedCell, dsp::test::kSilenceWord);
        board.power.switchOn();
        task.tick();
    }

    /// The word the chip holds in a cell.
    // uses-cert: stamp GOLD ADFA-463F-E0F7-8520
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
// uses-cert: stamp GOLD 9557-B3CD-C7B6-A384
struct DspPortsOf {
    dsp::AudioMailbox mailbox;
    dsp::AudioSnapshot snapshot;
    dsp_ports::SourceRouteAdapter route{mailbox};
    dsp_ports::RoutedSourceAdapter routed{snapshot};
    dsp_ports::SoundProfileSinkAdapter sink{mailbox, snapshot};
};

/// The adapter over a status the test publishes and a scripted task.
// uses-cert: stamp GOLD B40A-715E-9E8C-DC38
struct ScriptRig {
    /// A running DSP with this input and this source chosen.
    // uses-cert: stamp GOLD 3780-6728-272F-E54D
    explicit ScriptRig(dsp::SourceIndex input = dsp::SourceIndex::Radio,
                       svc::AudioSource chosen = svc::AudioSource::Esp32)
        : selector{others.ports(), chosen}
    {
        publish(dsp::DspState::Running, input);
    }

    // uses-cert: stamp GOLD 208A-515F-D20C-98E0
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
// uses-cert: stamp GOLD E716-9A99-15EC-841F
TEST(StoredProfile, RestoresSoundAndSourceButNotVolume)
{
    Rig rig;
    rig.task.tick();
    ASSERT_TRUE(rig.reapply());
    rig.reload();
    rig.preload(dsp::kCellMasterVolLeft, values::kVolumeMarkLeft);
    rig.preload(dsp::kCellMasterVolRight, values::kVolumeMarkRight);
    ASSERT_TRUE(rig.reapply());
    EXPECT_EQ(rig.held(dsp::kCellSourceSelectIndex),
              std::to_underlying(dsp::SourceIndex::Esp32));
    EXPECT_LT(rig.held(values::kTrimEsp32LeftCell), dsp::test::kUnityCell);
    EXPECT_TRUE(
        rig.sound.features.desired().eq.at(values::kProfileBandStage));
    EXPECT_EQ(rig.held(dsp::kCellMasterVolLeft), values::kVolumeMarkLeft);
    EXPECT_EQ(rig.held(dsp::kCellMasterVolRight), values::kVolumeMarkRight);
    EXPECT_TRUE(rig.others.log_.empty());
}

/// A download ships the beep shut: with the beep chosen it is opened again.
// uses-cert: stamp GOLD ADB9-D4BC-C851-7B6C
TEST(StoredProfile, OpensTheBeepAgainAfterANewDownload)
{
    Rig rig;
    rig.task.tick();
    ASSERT_TRUE(rig.selector.select(svc::AudioSource::Beep));
    ASSERT_TRUE(rig.reapply());
    rig.reload();
    ASSERT_EQ(rig.held(dsp::test::kBeepPressedCell), dsp::test::kSilenceWord);
    ASSERT_TRUE(rig.reapply());
    EXPECT_EQ(rig.held(dsp::kCellSourceSelectIndex),
              std::to_underlying(dsp::SourceIndex::Beep));
    EXPECT_EQ(rig.held(dsp::test::kBeepPressedCell), dsp::test::kUnityCell);
}

/// Without the supply nothing reaches the bus.
// uses-cert: stamp GOLD 9E9A-08DA-2417-1AB6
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
// uses-cert: stamp GOLD 560F-7FA0-5ADD-C9E4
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
// uses-cert: stamp GOLD 5D2E-51ED-79DE-99D6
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
// uses-cert: stamp GOLD 1212-FA43-FB83-89F4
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
// uses-cert: stamp GOLD FB4C-7D93-54B2-37C2
TEST(StoredProfile, StopsAtARefusedRoute)
{
    for (const auto& [cause, failure] :
         {std::pair{dsp::DspError::NotPowered, PortFailure::AnalogOff},
          std::pair{dsp::DspError::Timeout, PortFailure::Unavailable},
          std::pair{dsp::DspError::Unhealthy, PortFailure::Unavailable}}) {
        ScriptRig rig;
        values::ScriptedDsp chip{rig.dsp.mailbox, std::unexpected(cause)};
        EXPECT_EQ(rig.adapter.reapply(), std::unexpected(failure));
        EXPECT_EQ(chip.commands().size(), 1U);
    }
}

/// The failure of the sound is told as the port asks.
// uses-cert: stamp GOLD E618-11B6-9C6D-68B5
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
// uses-cert: stamp GOLD BCDF-0E2B-F097-F5AB
TEST(StoredProfile, TimesOutWithoutATask)
{
    ScriptRig rig{dsp::SourceIndex::Esp32};
    EXPECT_EQ(rig.adapter.reapply(), std::unexpected(PortFailure::Timeout));
    EXPECT_FALSE(rig.dsp.mailbox.takeNext());
}

/// A change of source from another task does not interleave with it.
// uses-cert: stamp GOLD 453D-2790-A6C7-7238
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
