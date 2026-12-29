// uses-cert: stamp-file GOLD 8BC8-D380-6C10-C827
/// @file
/// Host tests of the FM audio of the signal port: the ACF state of the
/// last FM measure, absent in DAB and when it was not read.

#include <gtest/gtest.h>

#include "../radio_core/fake_radio_health_source.hpp"
#include "../radio_core/fake_radio_time.hpp"
#include "../radio_core/service_fakes.hpp"
#include "fm_audio_test_values.hpp"
#include "radio/tune_stamp_box.hpp"
#include "radio_api/signal_meter_adapter.hpp"

namespace {

using radio::AcfConvergence;
using radio::StereoPilot;

/// A booted radio on FM and the port over it.
// uses-cert: stamp GOLD F277-AE78-6861-CB10
struct Rig {
    radio_test::FakeRadioHealthSource source;
    radio_test::FakeAnalog analog;
    radio_test::FakeRadioTime time;
    radio::TuneStampBox tunes{time};
    radio_api::SignalMeterAdapter adapter{source, analog, tunes};

    // uses-cert: stamp GOLD F2D1-870B-EB0F-0FF3
    Rig()
    {
        source.value.chip = {radio::Band::Fm, radio::ChipRun::Booted};
        source.value.fm = radio::FmSignal{
            .rssi = {radio_test::kAudioRssi},
            .snr = core::Level<core::dB>{radio_test::kAudioSnr}};
    }

    /// The FM audio the port gives.
    // uses-cert: stamp GOLD C089-49E7-79B9-03EF
    [[nodiscard]] std::optional<api::FmAudioView> audio() const
    {
        const auto view = adapter.quality();
        return view ? view->fmAudio : std::nullopt;
    }
};

/// A settled state with this pilot and separation.
// uses-cert: stamp GOLD DA92-93DB-85C2-AA78
radio::FmAcfState acfWith(StereoPilot pilot, std::int32_t separation)
{
    const radio::AcfFunctionState settled{
        .convergence = AcfConvergence::Settled};
    return {.softMute = settled,
            .highCut = settled,
            .blend = settled,
            .attenuation = core::Level<core::dB>{radio_test::kAudioSoftMuteDb},
            .highCutFrequency =
                core::Frequency<core::Hz>{radio_test::kAudioHighCutHz},
            .pilot = pilot,
            .separation = radio::StereoSeparation{separation}};
}

}  // namespace

/// Each value of the state reaches the view with its unit.
// uses-cert: stamp GOLD 99D5-E7B0-B2FD-9A07
TEST(FmAudioAdapter, TheAcfStateBecomesTheFmAudio)
{
    Rig rig;
    rig.source.value.fm->acf = acfWith(StereoPilot::Present,
                                       radio_test::kAudioSeparationPct);
    const auto audio = rig.audio();
    ASSERT_TRUE(audio.has_value());
    EXPECT_EQ(audio->mode, api::FmAudioMode::Stereo);
    EXPECT_EQ(audio->separation.value(), radio_test::kAudioSeparationPct);
    EXPECT_EQ(audio->highCut.value(), radio_test::kAudioHighCutHz);
    EXPECT_EQ(audio->softMute.value(), radio_test::kAudioSoftMuteDb);
    EXPECT_EQ(audio->settling, api::FmAudioSettling::Settled);
}

/// Stereo needs both the pilot and some separation.
// uses-cert: stamp GOLD 1121-59F5-07DD-C93E
TEST(FmAudioAdapter, NoPilotOrNoSeparationIsMono)
{
    Rig rig;
    rig.source.value.fm->acf = acfWith(
        StereoPilot::Absent, radio_test::kAudioFullSeparationPct);
    const auto noPilot = rig.audio();
    rig.source.value.fm->acf = acfWith(StereoPilot::Present, 0);
    const auto blended = rig.audio();
    ASSERT_TRUE(noPilot.has_value());
    ASSERT_TRUE(blended.has_value());
    EXPECT_EQ(noPilot->mode, api::FmAudioMode::Mono);
    EXPECT_EQ(noPilot->separation.value(),
              radio_test::kAudioFullSeparationPct);
    EXPECT_EQ(blended->mode, api::FmAudioMode::Mono);
}

/// One function still moving is enough to say settling.
// uses-cert: stamp GOLD 3397-D9AF-A51E-3278
TEST(FmAudioAdapter, OneMovingFunctionIsSettling)
{
    Rig rig;
    auto state = acfWith(StereoPilot::Present,
                         radio_test::kAudioSeparationPct);
    for (auto* function : {&state.softMute, &state.highCut, &state.blend}) {
        const auto kept = *function;
        function->convergence = AcfConvergence::Settling;
        rig.source.value.fm->acf = state;
        const auto audio = rig.audio();
        ASSERT_TRUE(audio.has_value());
        EXPECT_EQ(audio->settling, api::FmAudioSettling::Settling);
        *function = kept;
    }
}

/// An FM measure without the ACF state has no FM audio.
// uses-cert: stamp GOLD 9741-56EA-6707-3EB9
TEST(FmAudioAdapter, FmWithoutAcfHasNoAudio)
{
    Rig rig;
    const auto view = rig.adapter.quality();
    ASSERT_TRUE(view.has_value());
    EXPECT_FALSE(view->fmAudio.has_value());
}

/// In DAB the FM audio stays empty, even with an old FM state.
// uses-cert: stamp GOLD B400-0671-7C00-99DF
TEST(FmAudioAdapter, DabHasNoFmAudio)
{
    Rig rig;
    rig.source.value.fm->acf = acfWith(StereoPilot::Present,
                                       radio_test::kAudioSeparationPct);
    rig.source.value.chip.band = radio::Band::Dab;
    rig.source.value.dab = radio::DabSignal{};
    const auto view = rig.adapter.quality();
    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->band, api::TunerBand::Dab);
    EXPECT_FALSE(view->fmAudio.has_value());
}
