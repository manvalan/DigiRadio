// uses-cert: stamp-file GOLD B649-9CD4-9177-7A0F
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
// uses-cert: stamp GOLD 45B8-E340-67C6-55D9
boot::HttpResponse slideTo(AppRadio& radio, const char* db)
{
    const auto got = radio.get();
    EXPECT_EQ(got.status, boot::HttpStatus::Ok) << got.body;
    return radio.put(appBody(got.body, db));
}

// uses-cert: stamp GOLD BA82-267D-FDBC-7604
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

// uses-cert: stamp GOLD 6A57-DBB9-4B0E-4A00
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
// uses-cert: stamp GOLD 8315-B38F-F9CA-7C93
void chooseAndSave(Board& board, const char* db)
{
    AppRadio radio(board);
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(slideTo(radio, db).status, boot::HttpStatus::Ok);
    radio.run(app_test::kRoundsToWrite);
}

// uses-cert: stamp GOLD 7F82-E864-5B6C-F5EE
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
// uses-cert: stamp GOLD 81EF-3EAD-0B68-E90A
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
// uses-cert: stamp GOLD F092-3728-F1E5-8A4F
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
// uses-cert: stamp GOLD BF75-A694-F787-0399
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
