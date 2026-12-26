// uses-cert: stamp-file GOLD A086-9B2C-0AFC-8E32
/// @file
/// The mixer route of program v6 over what main/ composes: the route, the v6
/// adapter, the recording port and the DSP task on a fake chip.

#include <gtest/gtest.h>

#include <string>

#include "api/sound_v6_endpoints.hpp"
#include "dsp_ports/level_meters_adapter.hpp"
#include "main_glue/mixer_glue_constants.hpp"
#include "main_glue/standby_switch.hpp"
#include "sound_v6_wiring.hpp"

namespace {

using app_test::appBody;
using app_test::AppRadio;

/// The composed radio with the mixer route of v6 and the switch-off.
// uses-cert: stamp GOLD EDFF-F930-D533-F61A
struct ScenedRadio {
    // uses-cert: stamp GOLD A48C-C7F0-3C1F-C126
    explicit ScenedRadio(glue_test::Board& board) : radio(board) {}

    /// PUT /api/audio/mixer.
    // uses-cert: stamp GOLD 25AE-AE1E-BABE-E21C
    boot::HttpResponse put(const std::string& body)
    {
        return route.handle(
            {boot::HttpMethod::Put, api::kAudioMixerPath, body});
    }

    /// The body GET answers now.
    // uses-cert: stamp GOLD BFEF-8B2B-C909-7637
    std::string shown()
    {
        return route
            .handle({boot::HttpMethod::Get, api::kAudioMixerPath, {}})
            .body;
    }

    AppRadio radio;
    firmware::SoundV6Side sound{
        {radio.chip.bench.mailbox, radio.chip.bench.snapshot},
        radio.ports.mixer, radio.side.sound.records};
    dsp_ports::LevelMetersAdapter meters{radio.chip.bench.snapshot,
        radio.chip.bench.demand, radio.chip.bench.board.clock};
    api::SceneMixerEndpoint route{{sound.mixer, meters}, radio.gate};
    app_test::StandbySwitch switched{radio};
};

/// The 409 of a held sound with the mixer as it is.
// uses-cert: stamp GOLD FBA4-E820-07E5-EF68
std::string heldBody(const std::string& reason, const std::string& shown)
{
    return R"({"error":"sound_held","reason":")" + reason + R"(","mixer":)"
        + shown + "}";
}

/// Whether the body shows the strip with that start of its members.
// uses-cert: stamp GOLD 96B8-E02E-F4CD-0968
bool shows(const std::string& body, const std::string& strip)
{
    return body.find(strip) != std::string::npos;
}

}  // namespace

/// A raise of the volume is refused; the mute asked with it is made and the
/// answer shows the mixer as it then is.
// uses-cert: stamp GOLD 9986-69EA-2CA9-3B07
TEST(AppSceneMixerContract, ARefusedRaiseDoesNotStopTheMuteOfItsRequest)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    scened.radio.chip.bench.hold.hold(dsp::HoldReason::Restart);

    const auto held = scened.put(app_test::kMuteOutputAndRaise);

    const auto now = scened.shown();
    EXPECT_EQ(held.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(held.body, heldBody("restart_pending", now));
    EXPECT_TRUE(shows(now, app_test::kToslinkShownMuted)) << now;
}

/// Of the strips what only closes is made, what opens is not, and the lower
/// speaker level is made and saved.
// uses-cert: stamp GOLD 48F6-2463-7C5B-CBB2
TEST(AppSceneMixerContract, OfAMixedChangeWhatClosesIsMadeAndSaved)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    scened.radio.chip.bench.hold.hold(dsp::HoldReason::Standby);

    const auto held = scened.put(app_test::kMixedScene);

    const auto now = scened.shown();
    EXPECT_EQ(held.body, heldBody("standby", now));
    EXPECT_TRUE(shows(now, app_test::kRadioShownMuted)) << now;
    EXPECT_TRUE(shows(now, app_test::kEsp32ShownAsShipped)) << now;
    EXPECT_DOUBLE_EQ(app_test::savedDb(scened.radio),
                     app_test::kLoweredVolumeDb);
}

/// A change that only closes passes a held sound.
// uses-cert: stamp GOLD C1F8-725F-CD46-30AB
TEST(AppSceneMixerContract, AStoppingRadioStillTakesWhatCloses)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    scened.radio.chip.bench.hold.hold(dsp::HoldReason::Stopping);

    const auto closed = scened.put(app_test::kCloseAndLower);

    EXPECT_EQ(closed.status, boot::HttpStatus::Ok) << closed.body;
}

/// The wake-up of a person releases the hold before it opens again: the same
/// change then passes and nothing is left held.
// uses-cert: stamp GOLD 29BC-0348-B903-1999
TEST(AppSceneMixerContract, TheWakeUpReleasesItsHoldAndThenOpens)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    scened.switched.stopWithAFailedCut();
    ASSERT_EQ(scened.put(app_test::kRaiseSpeaker).status,
              boot::HttpStatus::Conflict);

    scened.switched.quiet.playAsked();

    EXPECT_EQ(scened.radio.chip.bench.hold.reason(), std::nullopt);
    EXPECT_FALSE(scened.radio.side.listening.standby.held());
    EXPECT_EQ(scened.put(app_test::kRaiseSpeaker).status,
              boot::HttpStatus::Ok);
}

/// What GET of the profile answers once the strips are that way.
// uses-cert: stamp GOLD 0A72-8248-4351-2F72
boot::HttpResponse profileAfter(ScenedRadio& scened, const char* strips)
{
    EXPECT_EQ(scened.put(strips).status, boot::HttpStatus::Ok);
    return scened.radio.get();
}

/// Whether GET of the profile answered and named that source.
// uses-cert: stamp GOLD F50D-9933-3734-4632
bool names(const boot::HttpResponse& got, const std::string& source)
{
    return got.status == boot::HttpStatus::Ok
        && shows(got.body, R"("active_source":")" + source + '"');
}

/// An input opened behind the selector does not rename the source.
// uses-cert: stamp GOLD C2CE-44AA-B803-3EB9
TEST(AppProfileSource, IsTheChosenOneWhateverTheStripsHaveOpen)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    for (const auto routed :
         {svc::AudioSource::Bluetooth, svc::AudioSource::Beep}) {
        ASSERT_TRUE(scened.radio.chip.ports.route.route(routed));

        const auto got = scened.radio.get();

        EXPECT_TRUE(names(got, "radio")) << got.body;
    }
}

/// A scene that leaves the esp32 input open the widest keeps the profile.
// uses-cert: stamp GOLD 0A97-B3E5-C990-1F9F
TEST(AppProfileSource, IsStillShownAfterASceneThatOpensTheEsp32)
{
    glue_test::Board board;
    ScenedRadio scened(board);

    const auto got = profileAfter(scened, app_test::kOnlyEsp32);

    EXPECT_TRUE(names(got, "radio")) << got.body;
}

/// A new volume sent back after such a scene leaves its strips alone.
// uses-cert: stamp GOLD 06E6-C823-9852-5016
TEST(AppProfileSource, TakesAVolumeAfterASceneAndLeavesItsStrips)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    const auto got = profileAfter(scened, app_test::kOnlyEsp32);
    const auto scene = scened.shown();

    const auto put =
        scened.radio.put(appBody(got.body, app_test::kSliderMiddle));

    EXPECT_EQ(put.status, boot::HttpStatus::Ok) << put.body;
    const auto inputs = [](const std::string& body) {
        return body.substr(0, body.find(R"("outputs")"));
    };
    EXPECT_EQ(inputs(scened.shown()), inputs(scene));
}

/// With every input closed the profile is still answered.
// uses-cert: stamp GOLD 56AF-EC80-B51D-3B78
TEST(AppProfileSource, IsAnsweredWithEveryInputClosed)
{
    glue_test::Board board;
    ScenedRadio scened(board);

    const auto got = profileAfter(scened, app_test::kEveryInputClosed);

    EXPECT_TRUE(names(got, "radio")) << got.body;
}

/// The beep chosen through the profile is the one shown, and the radio again
/// once it is chosen back.
// uses-cert: stamp GOLD B40E-D56B-589B-7F2B
TEST(AppProfileSource, FollowsWhatTheProfileChooses)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    for (const char* source : {"beep", "radio"}) {
        std::string body = scened.radio.get().body;
        const std::string key = R"("active_source":")";
        const auto from = body.find(key) + key.size();
        body.replace(from, body.find('"', from) - from, source);

        const auto put =
            scened.radio.put(appBody(body, app_test::kSliderMiddle));

        ASSERT_EQ(put.status, boot::HttpStatus::Ok) << put.body;
        EXPECT_TRUE(names(scened.radio.get(), source));
    }
}

/// The product's module sends sound: Bluetooth is shown and refused as an
/// input that cannot be used.
// uses-cert: stamp GOLD 1502-F038-CCA6-B753
TEST(AppSceneMixerContract, TheBluetoothInputIsUnavailableOnBothRoutes)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    api::SceneShelfEndpoint shelf{scened.sound.mixer, scened.radio.gate};

    const auto now = scened.shown();
    EXPECT_TRUE(shows(now, app_test::kRadioShownAvailable)) << now;
    EXPECT_TRUE(shows(now, app_test::kBluetoothShownUnavailable)) << now;
    EXPECT_TRUE(shows(now, app_test::kEsp32ShownAvailable)) << now;
    const auto edited = scened.put(app_test::kOpenBluetooth);
    const auto recalled = shelf.handle({boot::HttpMethod::Post,
        api::kMixerScenesPath, app_test::kPhoneScene});
    EXPECT_EQ(edited.body, app_test::kNoBluetoothBody);
    EXPECT_EQ(recalled.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(recalled.body, app_test::kNoBluetoothBody);
    EXPECT_EQ(scened.shown(), now);
}

/// Under a hold, an input cannot be reopened when every input is closed.
// uses-cert: stamp GOLD 7803-7654-DFAF-8145
TEST(AppSceneMixerContract, AHeldSoundReopensNoInputWhenAllAreClosed)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    ASSERT_EQ(scened.put(app_test::kEveryInputClosed).status,
              boot::HttpStatus::Ok);
    scened.radio.chip.bench.hold.hold(dsp::HoldReason::Standby);
    const auto closed = scened.shown();

    const auto held = scened.put(app_test::kReopenRadio);

    EXPECT_EQ(held.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(held.body, heldBody("standby", closed));
    EXPECT_EQ(scened.shown(), closed);
}

/// With every input closed and no hold the mixer route opens one again.
// uses-cert: stamp GOLD B6E1-FA6C-68AD-F36A
TEST(AppSceneMixerContract, AnInputIsReopenedWhenAllAreClosed)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    ASSERT_EQ(scened.put(app_test::kEveryInputClosed).status,
              boot::HttpStatus::Ok);

    const auto put = scened.put(app_test::kReopenRadio);

    EXPECT_EQ(put.status, boot::HttpStatus::Ok) << put.body;
    EXPECT_TRUE(shows(scened.shown(), app_test::kRadioShownAvailable))
        << scened.shown();
}

/// With every input closed and no hold the mixer route still moves the
/// speaker level, which asks the chip read of the volume.
// uses-cert: stamp GOLD F645-44C7-E6F6-48BE
TEST(AppSceneMixerContract, TheSpeakerIsMovedWhenAllInputsAreClosed)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    ASSERT_EQ(scened.put(app_test::kEveryInputClosed).status,
              boot::HttpStatus::Ok);

    const auto put = scened.put(app_test::kRaiseSpeaker);

    EXPECT_EQ(put.status, boot::HttpStatus::Ok) << put.body;
}

/// Under a hold, a request that closes and also opens an input that may not
/// be used is refused whole: nothing closes, the volume stays.
// uses-cert: stamp GOLD AC31-D2AF-2937-DE2B
TEST(AppSceneMixerContract, AHeldMixedChangeWithAnUnavailableInputIsWhole)
{
    glue_test::Board board;
    ScenedRadio scened(board);
    scened.radio.chip.bench.hold.hold(dsp::HoldReason::Standby);
    const auto before = scened.shown();
    const auto saved = app_test::savedDb(scened.radio);

    const auto refused = scened.put(app_test::kMixedWithBluetooth);

    EXPECT_EQ(refused.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(refused.body, app_test::kNoBluetoothBody);
    EXPECT_EQ(scened.shown(), before);
    EXPECT_EQ(app_test::savedDb(scened.radio), saved);
}
