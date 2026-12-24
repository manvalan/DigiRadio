// uses-cert: stamp-file GOLD DF6F-1471-AEA3-541B
/// @file
/// The mixer of the app over what main/ composes: the route, the recording
/// port, the DSP adapter and the DSP task on a fake chip.

#include <gtest/gtest.h>

#include <string>

#include "api/mixer_endpoint.hpp"
#include "dsp/audio_constants.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/path_constants.hpp"
#include "dsp_ports/level_meters_adapter.hpp"
#include "main_glue/app_contract_rig.hpp"
#include "main_glue/mixer_glue_constants.hpp"
#include "safeload_log.hpp"

namespace {

using app_test::AppRadio;

/// The composed radio with its mixer route.
// uses-cert: stamp GOLD EA32-E536-3D2E-BA81
struct MixedRadio {
    // uses-cert: stamp GOLD 8A24-236B-1647-DE88
    explicit MixedRadio(glue_test::Board& board) : radio(board) {}

    /// GET or PUT /api/audio/mixer.
    // uses-cert: stamp GOLD 7583-27A5-D575-C102
    boot::HttpResponse ask(boot::HttpMethod method,
                           const std::string& body = "")
    {
        return route.handle({method, api::kAudioMixerPath, body});
    }

    /// Stops the task, so that the writes of the bus may be read.
    // uses-cert: stamp GOLD 4046-57DE-E6CB-99DA
    void stop()
    {
        radio.chip.thread.request_stop();
        radio.chip.thread.join();
    }

    /// The last word safeloaded into a cell.
    // uses-cert: stamp GOLD 9CE9-7138-9B0C-9CC7
    std::int32_t lastWord(std::uint16_t cell)
    {
        const auto words =
            dsp::test::wordsOf(radio.chip.bench.board.bus, cell);
        return words.empty() ? -1 : words.back();
    }

    AppRadio radio;
    dsp_ports::LevelMetersAdapter meters{radio.chip.bench.snapshot,
        radio.chip.bench.demand, radio.chip.bench.board.clock};
    api::MixerEndpoint route{{radio.ports.mixer, meters}, radio.gate};
};

}  // namespace

/// A request moves the trim, the source mute and the speaker, and no more.
// uses-cert: stamp GOLD AFF2-1EBF-99B7-5238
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
// uses-cert: stamp GOLD 5142-DCC8-5FAE-057A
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
// uses-cert: stamp GOLD FAE9-FA05-8E3D-6E69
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
