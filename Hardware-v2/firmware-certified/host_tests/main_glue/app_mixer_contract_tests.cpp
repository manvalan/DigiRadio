// uses-cert: stamp-file GOLD DD69-0320-7A70-FBB6
/// @file
/// The mixer of the app over what main/ composes: the route, the recording
/// port, the DSP adapter and the DSP task on a fake chip.

#include <gtest/gtest.h>

#include <string>

#include "api/mixer_endpoint.hpp"
#include "composition/quiet_sequence.hpp"
#include "dsp/audio_constants.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/path_constants.hpp"
#include "dsp_ports/level_meters_adapter.hpp"
#include "dsp_ports/sound_hold_adapter.hpp"
#include "fake_analog_preference.hpp"
#include "main_glue/app_contract_rig.hpp"
#include "main_glue/mixer_glue_constants.hpp"
#include "power/listening_constants.hpp"
#include "safeload_log.hpp"

namespace {

using app_test::AppRadio;

/// The composed radio with its mixer route.
// uses-cert: stamp GOLD FFF4-89AE-76B3-C5D6
struct MixedRadio {
    // uses-cert: stamp GOLD 1534-2741-0F73-B2AB
    explicit MixedRadio(glue_test::Board& board) : radio(board) {}

    /// GET or PUT /api/audio/mixer.
    // uses-cert: stamp GOLD AE6A-0476-A03C-7CEE
    boot::HttpResponse ask(boot::HttpMethod method,
                           const std::string& body = "")
    {
        return route.handle({method, api::kAudioMixerPath, body});
    }

    /// Stops the task, so that the writes of the bus may be read.
    // uses-cert: stamp GOLD 61AC-FEBC-79CE-BD9D
    void stop()
    {
        radio.chip.thread.request_stop();
        radio.chip.thread.join();
    }

    /// The last word safeloaded into a cell.
    // uses-cert: stamp GOLD 12A4-C5F7-B290-67B5
    std::int32_t lastWord(std::uint16_t cell)
    {
        const auto words =
            dsp::test::wordsOf(radio.chip.bench.board.bus, cell);
        return words.empty() ? -1 : words.back();
    }

    /// Ticks the task again, after a look at the bus.
    // uses-cert: stamp GOLD 6B6A-1FEC-4BF3-8A1A
    void restart()
    {
        radio.chip.thread = std::jthread(dsp_ports::test::runTask,
                                         std::ref(radio.chip.bench.task));
    }

    AppRadio radio;
    dsp_ports::LevelMetersAdapter meters{radio.chip.bench.snapshot,
        radio.chip.bench.demand, radio.chip.bench.board.clock};
    api::MixerEndpoint route{{radio.ports.mixer, meters}, radio.gate};
};

/// An analog domain whose switch-off fails: it stays on.
// uses-cert: stamp GOLD 7BAF-2391-8C2A-4A8E
class StuckOn final : public power::IAnalogControl {
public:
    // uses-cert: stamp GOLD 502D-D267-3D2A-A3CC
    platform::PlatformStatus turnOn(const platform::ExplicitCommand&,
                                    core::Instant<core::ms>) override
    {
        return {};
    }

    // uses-cert: stamp GOLD ACD6-490C-5DCC-19F8
    platform::PlatformStatus turnOff(
        const platform::ExplicitCommand&) override
    {
        return std::unexpected(platform::PlatformError::Driver);
    }

    // uses-cert: stamp GOLD 9F7D-D8C4-E1AE-361C
    power::AnalogStatus state(core::Instant<core::ms>) const override
    {
        return {power::AnalogState::On, {}, {}, {}};
    }
};

/// The composed radio with the ordered switch-off of main/ over the gate.
// uses-cert: stamp GOLD 2D7C-8725-DCBE-3040
struct StandbyRadio : MixedRadio {
    using MixedRadio::MixedRadio;

    /// A person's stop whose cut fails: the radio stays in standby, on.
    // uses-cert: stamp GOLD 218B-2933-EF36-FD12
    void stopWithAFailedCut()
    {
        const core::Instant<core::ms> now{core::Delay<core::ms>{0}};
        quiet.begin(
            {power::OffCause::Person, commands::Channel::Http}, now);
        quiet.tick(now + power::kQuietSettle);
    }

    power_test::FakeAnalogPreference preference;
    commands::CommandDispatcher dispatcher{preference};
    StuckOn domain;
    dsp_ports::SoundHoldAdapter stopping{
        radio.chip.bench.hold, dsp::HoldReason::Stopping};
    dsp_ports::SoundHoldAdapter standby{
        radio.chip.bench.hold, dsp::HoldReason::Standby};
    composition::QuietSequence quiet{{radio.side.listening.standby,
        dispatcher, domain, stopping, standby}};
};

/// How the mixer route starts its refusal in standby.
constexpr std::string_view kMixerHeldInStandby =
    R"({"error":"sound_held","reason":"standby",)";

/// The body of a write refused in standby.
constexpr std::string_view kHeldInStandby =
    R"({"error":"sound_held","reason":"standby"})";

}  // namespace

/// In standby a change that opens is told why and nothing reaches the chip.
// uses-cert: stamp GOLD 9397-10D1-8F8B-C2C9
TEST(AppMixerContract, StandbyTakesNothingThatOpens)
{
    glue_test::Board board;
    StandbyRadio standing(board);
    standing.stopWithAFailedCut();
    standing.stop();
    const auto& bus = standing.radio.chip.bench.board.bus;
    const auto before = bus.writes().size();
    standing.restart();

    const auto opened =
        standing.ask(boot::HttpMethod::Put, app_test::kOpenRadio);
    const auto raised =
        standing.ask(boot::HttpMethod::Put, app_test::kRaiseSpeaker);
    const auto profile = standing.radio.put(app_test::appBody(
        standing.radio.get().body, app_test::kLoudProfileDb));
    standing.stop();

    EXPECT_EQ(opened.status, boot::HttpStatus::Conflict);
    EXPECT_TRUE(opened.body.starts_with(kMixerHeldInStandby)) << opened.body;
    EXPECT_TRUE(raised.body.starts_with(kMixerHeldInStandby)) << raised.body;
    EXPECT_EQ(profile.body, kHeldInStandby);
    EXPECT_EQ(bus.writes().size(), before);
}

/// The wake-up of a person opens the sound its own hold was keeping shut,
/// and from then on the same change passes.
// uses-cert: stamp GOLD 9F87-C6CB-51BF-B611
TEST(AppMixerContract, TheWakeUpOpensAndThenTheSameChangePasses)
{
    glue_test::Board board;
    StandbyRadio standing(board);
    standing.stopWithAFailedCut();

    standing.quiet.playAsked();

    EXPECT_FALSE(standing.radio.side.listening.standby.held());
    const auto woken = standing.ask(boot::HttpMethod::Get).body;
    EXPECT_NE(woken.find(R"("id":"radio","level_db":0.0,"muted":false)"),
              std::string::npos) << woken;
    EXPECT_EQ(
        standing.ask(boot::HttpMethod::Put, app_test::kRaiseSpeaker).status,
        boot::HttpStatus::Ok);
}

/// A request moves the trim, the source mute and the speaker, and no more.
// uses-cert: stamp GOLD 081C-F060-FEE6-381D
TEST(AppMixerContract, WritesTheCellsOfTheStripsItNames)
{
    glue_test::Board board;
    MixedRadio mixed(board);

    const auto put =
        mixed.ask(boot::HttpMethod::Put, app_test::kMixerRequest);
    EXPECT_EQ(put.status, boot::HttpStatus::Ok) << put.body;
    mixed.stop();

    const auto trim = *dsp::gainDbToFixed824(app_test::kAskedTrimDb);
    const auto& cells = dsp::kTrimCells[static_cast<std::size_t>(
        dsp::TrimInput::Bluetooth)];
    EXPECT_EQ(mixed.lastWord(dsp::addressOf(cells.front())), trim);
    EXPECT_EQ(mixed.lastWord(dsp::addressOf(cells.back())), trim);
    EXPECT_EQ(mixed.lastWord(dsp::kSourceMuteCells.left), dsp::kMuteClosed);
    EXPECT_EQ(mixed.lastWord(dsp::kOutputMuteCells.left), dsp::kMuteClosed);
    EXPECT_EQ(mixed.lastWord(dsp::kOutputMuteCells.right),
              dsp::kMuteClosed);
}

/// The speaker strip is the volume of the app, recorded as such.
// uses-cert: stamp GOLD 58E5-C80D-1F40-8DCE
TEST(AppMixerContract, TheSpeakerIsTheVolumeOfTheProfile)
{
    glue_test::Board board;
    MixedRadio mixed(board);

    ASSERT_EQ(mixed.ask(boot::HttpMethod::Put, app_test::kMixerRequest)
                  .status,
              boot::HttpStatus::Ok);

    EXPECT_DOUBLE_EQ(app_test::shownDb(mixed.radio),
                     app_test::kAskedVolumeDb);
    EXPECT_DOUBLE_EQ(app_test::savedDb(mixed.radio),
                     app_test::kAskedVolumeDb);
    const auto got = mixed.ask(boot::HttpMethod::Get);
    EXPECT_NE(got.body.find(R"({"id":"bt_speaker","level_db":-25.0,)"
                            R"("muted":true,)"),
              std::string::npos) << got.body;
    EXPECT_NE(got.body.find(R"({"id":"bluetooth","level_db":-3.0,)"),
              std::string::npos) << got.body;
    EXPECT_NE(got.body.find(R"({"id":"radio","level_db":0.0,"muted":true,)"),
              std::string::npos) << got.body;
}

/// A refused request answers why and writes nothing.
// uses-cert: stamp GOLD 17AB-CDD3-7B12-1D35
TEST(AppMixerContract, ARefusedRequestWritesNothing)
{
    glue_test::Board board;
    MixedRadio mixed(board);
    const auto before = app_test::shownDb(mixed.radio);

    const auto put = mixed.ask(boot::HttpMethod::Put,
        R"({"outputs":[{"id":"bt_speaker","level_db":-25},)"
        R"({"id":"toslink","level_db":-3}]})");

    EXPECT_EQ(put.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(put.body, R"({"error":"fixed_level"})");
    EXPECT_DOUBLE_EQ(app_test::shownDb(mixed.radio), before);
}

/// A held sound is not raised, and says why; the same request passes after.
// uses-cert: stamp GOLD 51B0-9EB8-F6A0-E911
TEST(AppMixerContract, AHeldSoundRefusesToRaiseWithItsReason)
{
    glue_test::Board board;
    MixedRadio mixed(board);
    const auto before = app_test::savedDb(mixed.radio);
    mixed.radio.chip.bench.hold.hold(dsp::HoldReason::SleepFade);

    const auto held =
        mixed.ask(boot::HttpMethod::Put, app_test::kRaiseSpeaker);

    EXPECT_EQ(held.status, boot::HttpStatus::Conflict);
    EXPECT_TRUE(held.body.starts_with(
        R"({"error":"sound_held","reason":"sleep_fade",)")) << held.body;
    EXPECT_DOUBLE_EQ(app_test::savedDb(mixed.radio), before);
    mixed.radio.chip.bench.hold.release(dsp::HoldReason::SleepFade);
    EXPECT_EQ(
        mixed.ask(boot::HttpMethod::Put, app_test::kRaiseSpeaker).status,
        boot::HttpStatus::Ok);
}

/// While the sound is held a trim passes only when it lowers its input.
// uses-cert: stamp GOLD F77F-72DD-EB9E-EE26
TEST(AppMixerContract, AHeldSoundTakesOnlyALowerTrim)
{
    glue_test::Board board;
    MixedRadio mixed(board);
    mixed.radio.chip.bench.hold.hold(dsp::HoldReason::Restart);

    const auto lowered =
        mixed.ask(boot::HttpMethod::Put, app_test::kLowerTrim);
    const auto raised =
        mixed.ask(boot::HttpMethod::Put, app_test::kRaiseTrim);

    EXPECT_EQ(lowered.status, boot::HttpStatus::Ok) << lowered.body;
    EXPECT_TRUE(raised.body.starts_with(
        R"({"error":"sound_held","reason":"restart_pending",)")) << raised.body;
}

/// The mute of a request is applied although its raise is refused, and the
/// answer shows the mixer as it then is.
// uses-cert: stamp GOLD C267-E45F-AFD6-047B
TEST(AppMixerContract, ARefusedRaiseDoesNotStopTheMuteOfItsRequest)
{
    glue_test::Board board;
    MixedRadio mixed(board);
    mixed.radio.chip.bench.hold.hold(dsp::HoldReason::Restart);

    const auto held =
        mixed.ask(boot::HttpMethod::Put, app_test::kMuteAndRaise);
    const auto now = mixed.ask(boot::HttpMethod::Get).body;
    mixed.stop();

    EXPECT_EQ(held.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(held.body,
        R"({"error":"sound_held","reason":"restart_pending","mixer":)" + now
            + "}");
    EXPECT_NE(now.find(R"({"id":"bt_speaker","level_db":-6.0,)"
                       R"("muted":true,)"),
              std::string::npos) << now;
    EXPECT_NE(now.find(R"({"id":"bluetooth","level_db":0.0,)"),
              std::string::npos) << now;
    EXPECT_EQ(mixed.lastWord(dsp::kOutputMuteCells.left), dsp::kMuteClosed);
}

/// A lower speaker level applied before a refusal is saved as after a
/// success.
// uses-cert: stamp GOLD CB93-42E7-7B78-BAE1
TEST(AppMixerContract, ALowerSpeakerLevelAppliedByARefusedRequestIsSaved)
{
    glue_test::Board board;
    MixedRadio mixed(board);
    mixed.radio.chip.bench.hold.hold(dsp::HoldReason::Restart);

    const auto held =
        mixed.ask(boot::HttpMethod::Put, app_test::kLowerAndRaise);

    EXPECT_EQ(held.status, boot::HttpStatus::Conflict);
    EXPECT_DOUBLE_EQ(app_test::savedDb(mixed.radio),
                     app_test::kLoweredVolumeDb);
}

/// As the ordered switch-off leaves it, standby taken and sound held: what
/// closes or lowers passes, and what opens waits for the hold to end.
// uses-cert: stamp GOLD BE12-DF41-0032-F84E
TEST(AppMixerContract, AStoppingRadioStillTakesWhatClosesOrLowers)
{
    glue_test::Board board;
    MixedRadio mixed(board);
    mixed.radio.chip.bench.hold.hold(dsp::HoldReason::Stopping);
    ASSERT_TRUE(mixed.radio.side.listening.standby.enter());

    const auto closed =
        mixed.ask(boot::HttpMethod::Put, app_test::kCloseAndLower);
    const auto opened =
        mixed.ask(boot::HttpMethod::Put, app_test::kOpenRadio);

    EXPECT_EQ(closed.status, boot::HttpStatus::Ok) << closed.body;
    EXPECT_TRUE(opened.body.starts_with(
        R"({"error":"sound_held","reason":"stopping",)")) << opened.body;
    mixed.radio.chip.bench.hold.release(dsp::HoldReason::Stopping);
    EXPECT_EQ(
        mixed.ask(boot::HttpMethod::Put, app_test::kOpenRadio).status,
        boot::HttpStatus::Ok);
}
