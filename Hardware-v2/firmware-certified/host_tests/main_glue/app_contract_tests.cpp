// uses-cert: stamp-file GOLD 6955-BB90-4ECC-412F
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

/// The levels GET shows.
// uses-cert: stamp GOLD B2D8-0AFC-2FE6-BA20
std::string shownLevels(const std::string& body)
{
    const auto from = body.find(R"("enhancements":)");
    return body.substr(from, body.find('}', from) - from);
}

/// The volume and then both levels, as the app sends them; each answer has
/// the status it reads.
// uses-cert: stamp GOLD CB2D-5B35-F2B6-7DB1
void sendVolumeAndLevels(AppRadio& radio, const char* db)
{
    for (const auto& answer :
         {slideTo(radio, db), radio.postStereo(app_test::kStereoBody),
          radio.postBass(app_test::kBassBody)}) {
        EXPECT_EQ(answer.status, boot::HttpStatus::Ok) << answer.body;
        EXPECT_NE(answer.body.find(R"("status":)"), std::string::npos);
    }
}

// uses-cert: stamp GOLD 5797-E4AD-B6E0-4BBD
TEST(AppContract, TheLevelsPostedAfterTheVolumeReachTheDspAndAreShown)
{
    Board board;
    AppRadio radio(board);
    radio.run(glue_test::kManyRounds);
    sendVolumeAndLevels(radio, app_test::kSliderLow);
    EXPECT_NE(shownLevels(radio.get().body).find(app_test::kShownLevels),
              std::string::npos);
    EXPECT_NEAR(shownDb(radio), app_test::kLowDb,
                glue_test::kShownTolerance);
    radio.run(app_test::kRoundsToWrite);
    EXPECT_EQ(savedDb(radio), app_test::kLowDb);
}

/// The next PUT of the app has the enhancements at zero, which keeps them.
// uses-cert: stamp GOLD AD9B-D011-915D-D1D3
TEST(AppContract, TheNextPutOfTheAppKeepsTheLevelsPosted)
{
    Board board;
    AppRadio radio(board);
    radio.run(glue_test::kManyRounds);
    sendVolumeAndLevels(radio, app_test::kSliderLow);
    EXPECT_EQ(slideTo(radio, app_test::kSliderTop).status,
              boot::HttpStatus::Ok);
    EXPECT_NE(shownLevels(radio.get().body).find(app_test::kShownLevels),
              std::string::npos);
}

// uses-cert: stamp GOLD 221F-E8CA-05C4-C9BC
TEST(AppContract, ALevelOutOfRangeIsRefusedAndTheChipKeepsItsOwn)
{
    Board board;
    AppRadio radio(board);
    radio.run(glue_test::kManyRounds);
    const auto before = shownLevels(radio.get().body);
    for (const auto& answer :
         {radio.postStereo(app_test::kLevelOverBody),
          radio.postBass(app_test::kLevelOverBody)}) {
        EXPECT_EQ(answer.status, boot::HttpStatus::BadRequest)
            << answer.body;
    }
    EXPECT_EQ(shownLevels(radio.get().body), before);
}

/// The audio routes over a DSP without its supply.
// uses-cert: stamp GOLD 1DFB-E19A-9A4B-6FEF
struct UnpoweredRoutes {
    // uses-cert: stamp GOLD B693-5924-35A5-BC30
    UnpoweredRoutes() { snapshot.publish({dsp::DspState::AnalogOff}); }

    dsp::AudioMailbox mailbox;
    dsp::AudioSnapshot snapshot;
    dsp_ports::DspSound sound{mailbox, snapshot};
    dsp_ports::AudioControlAdapter audio{mailbox, snapshot, sound};
    dsp_ports::EnhancementAdapter enhancement{mailbox, snapshot};
    app_test::AppRoutes routes{audio, enhancement};
};

/// Without the supply both routes answer what the audio profile answers.
// uses-cert: stamp GOLD CD99-6331-89E7-05D5
TEST(AppContract, WithoutTheDspTheLevelsAreRefusedAsTheProfileIs)
{
    UnpoweredRoutes off;
    const auto profile = off.routes.profile.handle(
        {boot::HttpMethod::Get, api::kAudioProfilePath, {}});
    EXPECT_NE(profile.status, boot::HttpStatus::Ok);
    for (auto* route :
         {&off.routes.enhance.stereo, &off.routes.enhance.bass}) {
        const auto answer = route->handle({boot::HttpMethod::Post,
            api::kBassEnhancePath, app_test::kBassBody});
        EXPECT_EQ(answer.status, profile.status);
        EXPECT_EQ(answer.body, profile.body);
    }
}

}  // namespace
