// uses-cert: stamp-file GOLD D972-FB04-5509-8F02
/// @file
/// What igiRadio does to change the volume, on the composition of main/.
/// Also run under ThreadSanitizer.

#include <gtest/gtest.h>

#include <string>

#include "api/json_keys.hpp"
#include "api/status_answers.hpp"
#include "composition/not_composed_endpoint.hpp"
#include "main_glue/app_contract_rig.hpp"

namespace {

using app_test::appBody;
using app_test::AppRadio;
using app_test::savedDb;
using app_test::shownDb;
using app_test::withObject;
using glue_test::Board;

/// Moves the slider: GET, then PUT of what it got.
// uses-cert: stamp GOLD 592E-D67E-2E55-DC3F
boot::HttpResponse slideTo(AppRadio& radio, const char* db)
{
    const auto got = radio.get();
    EXPECT_EQ(got.status, boot::HttpStatus::Ok) << got.body;
    return radio.put(appBody(got.body, db));
}

// uses-cert: stamp GOLD 424B-D372-93A4-B81F
TEST(AppContract, ThePutOfTheAppChangesTheMasterVolumeOfTheDsp)
{
    Board board;
    AppRadio radio(board);
    radio.run(glue_test::kManyRounds);
    for (const auto& [sent, db] :
         {std::pair{app_test::kSliderLow, app_test::kLowDb},
          std::pair{app_test::kSliderMiddle, app_test::kMiddleDb},
          std::pair{app_test::kSliderTop, app_test::kTopDb},
          std::pair{app_test::kSliderMute, app_test::kMuteDb}}) {
        const auto answer = slideTo(radio, sent);
        EXPECT_EQ(answer.status, boot::HttpStatus::Ok) << answer.body;
        EXPECT_NE(answer.body.find(R"("status":)"), std::string::npos);
        EXPECT_NEAR(shownDb(radio), db, glue_test::kShownTolerance);
    }
}

// uses-cert: stamp GOLD 2473-8E27-8430-31DF
TEST(AppContract, TheSourceTheRadioIsOnIsNeitherRoutedNorMuted)
{
    Board board;
    AppRadio radio(board);
    radio.run(glue_test::kManyRounds);
    const int muted = radio.chip.mute.mutes;
    const auto answer = slideTo(radio, app_test::kSliderLow);
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok) << answer.body;
    EXPECT_EQ(radio.chip.mute.mutes, muted);
    EXPECT_NE(radio.get().body.find(R"("active_source":"radio")"),
              std::string::npos);
}

/// Sets the slider and lets the state reach the NVS.
// uses-cert: stamp GOLD 83AB-0D20-8F73-4A14
void chooseAndSave(Board& board, const char* db)
{
    AppRadio radio(board);
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(slideTo(radio, db).status, boot::HttpStatus::Ok);
    radio.run(app_test::kRoundsToWrite);
}

// uses-cert: stamp GOLD 6057-7597-B3E8-B7EE
TEST(AppContract, TheNextPowerOnResumesTheVolumeOfTheApp)
{
    Board board;
    chooseAndSave(board, app_test::kSliderLow);
    AppRadio radio(board);
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(savedDb(radio), app_test::kLowDb);
    EXPECT_NEAR(shownDb(radio), app_test::kLowDb,
                glue_test::kShownTolerance);
}

/// The bottom of the slider is below what can be saved: the quietest level
/// is saved, not the volume before.
// uses-cert: stamp GOLD 98DC-1CBE-C27F-A893
TEST(AppContract, TheBottomOfTheSliderIsSavedAsTheQuietestVolume)
{
    Board board;
    chooseAndSave(board, app_test::kSliderMute);
    AppRadio radio(board);
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(savedDb(radio), app_test::kQuietestSavedDb);
    EXPECT_NEAR(shownDb(radio), app_test::kQuietestSavedDb,
                glue_test::kShownTolerance);
}

/// A loud choice comes back no louder than the resume ceiling, stays the
/// saved one, and a profile sent back as it came leaves it so.
// uses-cert: stamp GOLD 139B-CB62-4AD4-A7F7
TEST(AppContract, ALoudVolumeClimbsBackToTheResumeCeilingOnTheDsp)
{
    Board board;
    chooseAndSave(board, app_test::kSliderMiddle);
    AppRadio radio(board);
    radio.run(app_test::kRoundsToClimb);
    EXPECT_NEAR(shownDb(radio), app_test::kResumeTopDb,
                glue_test::kShownTolerance);
    const auto got = radio.get();
    const auto answer = radio.put(withObject(
        got.body, "enhancements",
        R"({"stereo_level":0,"bass_level":0,"voice_clean":false})"));
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok) << answer.body;
    EXPECT_EQ(savedDb(radio), app_test::kMiddleDb);
}

/// The levels cannot be changed by this image and the answer says so: the
/// app posts them only to a radio that declares "enhance". main/ gives both
/// routes this endpoint.
// uses-cert: stamp GOLD 98EE-EB27-C2AD-5D97
TEST(AppContract, BothEnhanceRoutesAnswerNotComposed)
{
    composition::NotComposedEndpoint route;
    for (const char* path :
         {api::kStereoEnhancePath, api::kBassEnhancePath}) {
        const auto answer = route.handle(
            {boot::HttpMethod::Post, path, app_test::kLevelBody});
        EXPECT_EQ(answer.status, boot::HttpStatus::ServiceUnavailable);
        EXPECT_EQ(answer.body,
                  api::errorAnswer(api::tokens::kNotComposed));
    }
}

}  // namespace

namespace {

/// A change of source asked by the app while the sound is held.
// uses-cert: stamp GOLD 66BB-9C10-C065-F544
boot::HttpResponse sourceWhileHeld(AppRadio& radio, dsp::HoldReason reason,
                                   const char* source)
{
    radio.run(glue_test::kManyRounds);
    const auto got = radio.get();
    std::string body = got.body;
    const std::string key = R"("active_source":"radio")";
    body.replace(body.find(key), key.size(),
                 std::string(R"("active_source":")") + source + '"');
    radio.chip.bench.hold.hold(reason);
    const auto answer = radio.put(body);
    radio.chip.bench.hold.release(reason);
    return answer;
}

}  // namespace

/// A held sound is told 409 sound_held with its reason, never 503 or 500,
/// whichever step of the change of source the DSP task refused.
// uses-cert: stamp GOLD EBCB-DEDB-C56C-B78A
TEST(AppContract, AChangeOfSourceWhileHeldIsTold409WithItsReason)
{
    for (const char* source : {"bluetooth", "beep"}) {
        Board board;
        AppRadio radio(board);
        const auto answer =
            sourceWhileHeld(radio, dsp::HoldReason::Stopping, source);
        EXPECT_EQ(answer.status, boot::HttpStatus::Conflict)
            << source << ": " << answer.body;
        EXPECT_NE(answer.body.find(
                      R"({"error":"sound_held","reason":"stopping")"),
                  std::string::npos)
            << answer.body;
    }
}
