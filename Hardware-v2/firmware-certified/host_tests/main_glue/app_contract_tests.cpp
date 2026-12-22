// uses-cert: stamp-file GOLD 2302-C285-98D5-CB66
/// @file
/// What igiRadio does to change the volume, on the composition of main/.
/// Also run under ThreadSanitizer.

#include <gtest/gtest.h>

#include <string>

#include "main_glue/app_contract_rig.hpp"

namespace {

using app_test::appBody;
using app_test::AppRadio;
using app_test::savedDb;
using app_test::shownDb;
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

// uses-cert: stamp GOLD FFFA-E008-0255-CEC1
TEST(AppContract, TheSourceTheRadioIsOnIsNeitherRoutedNorMuted)
{
    Board board;
    AppRadio radio(board);
    radio.run(glue_test::kManyRounds);
    const int muted = radio.mute.mutes;
    const auto answer = slideTo(radio, app_test::kSliderLow);
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok) << answer.body;
    EXPECT_EQ(radio.mute.mutes, muted);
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

}  // namespace
